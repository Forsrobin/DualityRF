#include "pipeline/RecordingAnalyzer.h"
#include "dsp/SpectrumAccumulator.h"
#include "storage/IqFileReader.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace duality {
namespace {

constexpr int kFftSize = 4096;
constexpr qint64 kCacheSamples = 2 * 1024 * 1024;
constexpr qint64 kAnalysisSamples = 4 * 1024 * 1024;

// Time-domain magnitude, independent of the FFT cache. Read every sample of
// short clips and a bounded window per column of longer ones, including both ends.
QVector<float> waveformPeaks(const QString &path, SampleFormat format)
{
    IqFileReader reader;
    if (!reader.open(path, format) || reader.totalSamples() == 0)
        return {};

    constexpr int kColumns = 72;
    std::array<Complex, 2048> block;
    const qint64 total = reader.totalSamples();
    const int columns = std::min<qint64>(total, kColumns);
    QVector<float> peaks(columns);
    float maximum = 0;
    for (int i = 0; i < columns; ++i) {
        const qint64 start = total * i / columns;
        const qint64 end = total * (i + 1) / columns;
        const qint64 count = std::min<qint64>(end - start, block.size());
        // On long captures spread the windows from the first to the last sample.
        const qint64 offset = start + (end - start - count) * i / std::max(1, columns - 1);
        if (reader.position() != offset)
            reader.seekSample(offset);
        const auto samples = std::span(block).first(count);
        if (reader.read(samples) != samples.size())
            return {};
        for (const auto &sample : samples) {
            const float power = std::norm(sample);
            if (std::isfinite(power))
                peaks[i] = std::max(peaks[i], power);
        }
        maximum = std::max(maximum, peaks[i]);
    }
    if (maximum > 0) {
        for (float &value : peaks)
            value = std::sqrt(value / maximum);
    }
    return peaks;
}

QVector<float> average(const QString &path, SampleFormat format, qint64 maxSamples,
                       QVector<double> *linear = nullptr)
{
    SpectrumAccumulator acc(kFftSize);
    IqFileReader reader;
    if (!reader.open(path, format))
        return {};
    std::vector<Complex> chunk(65536);
    qint64 remaining = std::min(reader.totalSamples(), maxSamples);
    while (remaining > 0) {
        const std::size_t got = reader.read(std::span(
            chunk.data(),
            std::min<qint64>(remaining, static_cast<qint64>(chunk.size()))));
        if (got == 0)
            break;
        acc.process(std::span(chunk.data(), got));
        remaining -= static_cast<qint64>(got);
    }
    if (acc.blocks() == 0)
        return {};
    if (linear)
        *linear = acc.linearAverage();
    return acc.averageDb();
}

RecordingAnalysis analyze(FftCache &cache, const QString &path, const RecordingMetadata &meta)
{
    RecordingAnalysis result;
    result.meta = meta;
    QVector<double> linear;
    if (auto cached = cache.lookup(meta.file); cached && !cached->isEmpty()) {
        result.spectrumDb = *cached;
        linear.reserve(cached->size());
        for (float db : std::as_const(*cached))
            linear.append(std::pow(10., db / 10.));
    } else {
        result.spectrumDb = average(path, meta.format, kAnalysisSamples, &linear);
        if (!result.valid())
            return result;
        cache.append(meta.file, result.spectrumDb);
    }
    result.stats = analyzeSpectrum(linear, meta.sampleRateHz);
    return result;
}

// Renders an offline waterfall: one FFT row per evenly spaced slice of the
// recording, covering the whole file regardless of its length.
QVector<QVector<float>> waterfallRows(const QString &path,
                                      SampleFormat format, int rows)
{
    QVector<QVector<float>> out;
    IqFileReader reader;
    if (!reader.open(path, format))
        return out;

    const qint64 total = reader.totalSamples();
    if (total < kFftSize)
        return out;
    const qint64 stride = std::max<qint64>(kFftSize, total / rows);

    SpectrumAccumulator acc(kFftSize);
    std::vector<Complex> block(kFftSize);
    for (qint64 pos = 0; pos + kFftSize <= total; pos += stride) {
        reader.seekSample(pos);
        if (reader.read(block) < block.size())
            break;
        acc.reset();
        acc.process(block);
        out.push_back(acc.averageDb());
    }
    return out;
}

} // namespace

RecordingAnalyzer::RecordingAnalyzer()
{
    m_pool.setMaxThreadCount(1);
}

RecordingAnalyzer::~RecordingAnalyzer()
{
    cancelComparison();
    cancelWaveforms();
    m_pool.waitForDone();
}

void RecordingAnalyzer::cancelWaveforms()
{
    ++m_waveformRequest;
}

void RecordingAnalyzer::requestWaveform(const Session &session, int row)
{
    if (row < 0 || row >= session.recordings().size())
        return;
    const auto &meta = session.recordings().at(row);
    const quint64 request = m_waveformRequest;
    m_pool.start([this, request, row, path = session.recordingPath(meta), format = meta.format] {
        if (request != m_waveformRequest)
            return;
        const auto peaks = waveformPeaks(path, format);
        QMetaObject::invokeMethod(this, [this, request, row, peaks] {
            if (request == m_waveformRequest)
                emit waveformReady(row, peaks);
        }, Qt::QueuedConnection);
    });
}

void RecordingAnalyzer::cacheRecording(Session &session, const RecordingMetadata &meta)
{
    m_pool.start([meta, path = session.recordingPath(meta), cache = session.fftCache()]() mutable {
        const auto db = average(path, meta.format, kCacheSamples);
        if (!db.isEmpty())
            cache.append(meta.file, db);
    });
}

void RecordingAnalyzer::cancelComparison()
{
    ++m_request;
}

void RecordingAnalyzer::compare(Session &session, int indexA, int indexB)
{
    const quint64 request = ++m_request;
    const auto &recordings = session.recordings();
    if (indexA < 0 || indexB < 0 || indexA >= recordings.size() || indexB >= recordings.size())
        return;
    const auto first = recordings[indexA], second = recordings[indexB];
    m_pool.start([this, request, first, second, pathA = session.recordingPath(first),
                  pathB = session.recordingPath(second), cache = session.fftCache()]() mutable {
        if (request != m_request)
            return;
        const auto a = analyze(cache, pathA, first);
        if (request != m_request)
            return;
        const auto b = pathA == pathB ? a : analyze(cache, pathB, second);
        if (request != m_request)
            return;
        QVector<QVector<float>> rows;
        if (a.valid())
            rows = waterfallRows(pathA, first.format, 256);
        QMetaObject::invokeMethod(this, [this, request, a, b, rows] {
            if (request == m_request)
                emit comparisonReady(a, b, rows);
        }, Qt::QueuedConnection);
    });
}

} // namespace duality
