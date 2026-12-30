#include "pipeline/CapturePipeline.h"

#include "core/Version.h"
#include "dsp/BandTrimmer.h"
#include "dsp/RxConditioner.h"
#include "dsp/SpectrumProcessor.h"
#include "sdr/IReceiver.h"
#include "storage/IqFileWriter.h"

#include <QDateTime>
#include <QFileInfo>

#include <algorithm>
#include <chrono>
#include <vector>

namespace duality {

namespace {
constexpr std::size_t kChunkSamples = 16384;
// Keep the existing limit per automatic recording. A longer signal is split.
constexpr qint64 kMaxSegmentSamples = 64 * 1024 * 1024;
}

CapturePipeline::CapturePipeline(SpectrumProcessor *spectrum, QObject *parent)
    : QObject(parent)
    , m_spectrum(spectrum)
{
    qRegisterMetaType<RecordingMetadata>("duality::RecordingMetadata");
}

CapturePipeline::~CapturePipeline()
{
    stop();
}

bool CapturePipeline::start(std::shared_ptr<ISDRDevice> device,
                            const Plan &plan)
{
    stop();

    IReceiver *rx = device ? device->receiver() : nullptr;
    if (!rx) {
        emit errorOccurred(tr("Selected device cannot receive"));
        return false;
    }
    const auto hw = receiverTuning(plan.params, plan.corrections,
        plan.corrections.offsetTuning ? device->frequencyRange() : Range{});
    if (!hw) {
        emit errorOccurred(tr("Invalid RX tuning. Check frequency and offset."));
        return false;
    }
    if (!rx->configure(*hw)) {
        emit errorOccurred(tr("Receiver rejected the stream parameters"));
        return false;
    }

    m_device = std::move(device);
    m_plan = plan;
    m_rxTuning = *hw;

    SpectrumProcessor::Config specCfg;
    m_spectrum->start(specCfg);

    m_worker = std::jthread([this](std::stop_token st) { workerLoop(st); });
    m_running = true;
    emit started(!m_plan.outputPath.isEmpty());
    return true;
}

void CapturePipeline::stop()
{
    if (m_worker.joinable()) {
        m_worker.request_stop();
        m_worker.join();
    }
    if (m_spectrum->running())
        m_spectrum->stop();
    m_device.reset();
    m_running = false;
    std::lock_guard lock(m_segMutex);
    m_segStartPath.clear();
    m_segStopRequested = false;
    m_segDropTrailing = 0;
}

void CapturePipeline::beginSegment(const QString &outputPath)
{
    std::lock_guard lock(m_segMutex);
    m_segStartPath = outputPath;
    m_segStopRequested = false;
}

void CapturePipeline::endSegment(qint64 dropTrailingSamples)
{
    std::lock_guard lock(m_segMutex);
    m_segStopRequested = true;
    m_segDropTrailing = std::max<qint64>(0, dropTrailingSamples);
}

RecordingMetadata CapturePipeline::makeMeta(const QString &outputPath,
                                            const QDateTime &startUtc,
                                            double sampleRateHz,
                                            double bandwidthHz,
                                            qint64 samples) const
{
    RecordingMetadata meta;
    const DeviceInfo &info = m_device->info();
    meta.file = QFileInfo(outputPath).fileName();
    meta.format = SampleFormat::Cs16;
    meta.deviceDriver = info.driver;
    meta.deviceLabel = info.label;
    meta.deviceSerial = info.serial;
    meta.frequencyHz = m_plan.params.frequencyHz;
    meta.sampleRateHz = sampleRateHz;
    meta.bandwidthHz = bandwidthHz;
    meta.rxGainDb = m_plan.params.gainDb;
    meta.dcRemoved = m_plan.corrections.removeDc;
    meta.iqBalanced = m_plan.corrections.balanceIq;
    meta.rxOffsetHz = m_rxTuning.frequencyHz - meta.frequencyHz;
    meta.txGainDb = m_plan.txGainDb;
    meta.startedUtc = startUtc;
    meta.samples = samples;
    meta.durationSec = sampleRateHz > 0.0 ? samples / sampleRateHz : 0.0;
    meta.trigger = m_plan.trigger;
    meta.concurrentTx = m_plan.concurrentTx;
    meta.softwareVersion = QLatin1String(kVersion);
    return meta;
}

void CapturePipeline::workerLoop(std::stop_token st)
{
    using clock = std::chrono::steady_clock;

    IReceiver *rx = m_device->receiver();
    if (!rx->start()) {
        QMetaObject::invokeMethod(
            this,
            [this] {
                m_running = false;
                emit errorOccurred(tr("Failed to start the receive stream"));
            },
            Qt::QueuedConnection);
        return;
    }

    // A run either records one manual file or monitors for auto segments.
    // Filter and write both incrementally so closing a long burst costs
    // just the last FFT block, trimming the quiet tail and committing it.
    const bool manual = !m_plan.outputPath.isEmpty();
    BandTrimmer trimmer(m_plan.params.sampleRateHz, m_plan.captureRangeHz);
    const double bandwidth = trimmer.passthrough() ? m_plan.params.bandwidthHz
                                                    : trimmer.bandwidthHz();
    std::unique_ptr<IqFileWriter> writer;
    if (manual)
        writer = std::make_unique<IqFileWriter>(m_plan.outputPath);

    const auto append = [&](std::span<const Complex> samples) {
        if (trimmer.passthrough())
            return writer->write(samples);
        const auto out = trimmer.processStream(samples);
        return out.empty() || writer->write(out);
    };

    const qint64 targetSamples =
        m_plan.durationSec > 0.0
            ? static_cast<qint64>(m_plan.durationSec *
                                  m_plan.params.sampleRateHz)
            : -1;

    std::vector<Complex> chunk(kChunkSamples);
    RxConditioner conditioner(m_plan.params, m_plan.corrections, m_rxTuning);
    qint64 total = 0;
    const QDateTime startedUtc = QDateTime::currentDateTimeUtc();
    auto lastProgress = clock::now();
    bool writeFailed = false;

    QDateTime segStart;
    std::vector<Complex> preRoll;
    const std::size_t preRollCap =
        static_cast<std::size_t>(std::max<qint64>(0, m_plan.preRollSamples));

    const auto finalizeSegment = [&](qint64 dropTrailing) {
        if (!writer)
            return true;
        auto segment = std::move(writer);
        const auto tail = trimmer.flushStream();
        const qint64 keep = segment->samplesWritten() +
                            static_cast<qint64>(tail.size()) - dropTrailing;
        if (keep <= 0 || keep < m_plan.minSegmentSamples) {
            QMetaObject::invokeMethod(
                this, [this] { emit segmentDiscarded(); },
                Qt::QueuedConnection);
            return true; // the uncommitted file is discarded
        }

        const QString path = segment->path();
        if ((!tail.empty() && !segment->write(tail)) ||
            !segment->finalize(dropTrailing))
            return false;
        const auto meta = makeMeta(path, segStart, trimmer.outputRateHz(),
                                   bandwidth, segment->samplesWritten());
        QMetaObject::invokeMethod(
            this, [this, meta] { emit segmentFinished(meta); },
            Qt::QueuedConnection);
        return true;
    };

    while (!st.stop_requested()) {
        // Pick up any pending segment command before touching samples.
        QString startPath;
        bool stopSeg = false;
        qint64 dropTrailing = 0;
        {
            std::lock_guard lock(m_segMutex);
            startPath = m_segStartPath;
            m_segStartPath.clear();
            stopSeg = m_segStopRequested;
            m_segStopRequested = false;
            dropTrailing = m_segDropTrailing;
            m_segDropTrailing = 0;
        }
        if (!manual && !startPath.isEmpty()) {
            if (!finalizeSegment(0)) {
                writeFailed = true;
                break;
            }
            segStart = QDateTime::currentDateTimeUtc().addMSecs(
                -static_cast<qint64>(preRoll.size() * 1000.0 / m_plan.params.sampleRateHz));
            writer = std::make_unique<IqFileWriter>(startPath, IqFileWriter::Mode::Atomic);
            trimmer.resetStream();
            if (!writer->isOpen() || (!preRoll.empty() && !append(preRoll))) {
                writeFailed = true;
                break;
            }
            preRoll.clear();
        }
        if (!manual && stopSeg && !finalizeSegment(dropTrailing)) {
            writeFailed = true;
            break;
        }

        std::size_t want = chunk.size();
        if (targetSamples >= 0)
            want = std::min<std::size_t>(want,
                                         static_cast<std::size_t>(targetSamples - total));
        const std::size_t got = rx->read(std::span(chunk.data(), want));
        if (got == 0)
            continue; // timeout/overflow; poll the stop token again

        // All views, triggers, pre-roll and files share the same logical IQ.
        conditioner.process(std::span(chunk.data(), got));
        m_spectrum->buffer()->write(std::span(chunk.data(), got));
        if (writer) {
            if (!append(std::span(chunk.data(), got))) {
                writeFailed = true;
                break;
            }
            if (!manual && writer->samplesWritten() >= kMaxSegmentSamples &&
                !finalizeSegment(0)) {
                writeFailed = true;
                break;
            }
        } else if (preRollCap > 0) {
            // Keep the most recent preRollCap samples ready to seed the next
            // segment.
            preRoll.insert(preRoll.end(), chunk.data(), chunk.data() + got);
            if (preRoll.size() > preRollCap)
                preRoll.erase(preRoll.begin(),
                              preRoll.begin() + (preRoll.size() - preRollCap));
        }
        total += static_cast<qint64>(got);

        if (clock::now() - lastProgress > std::chrono::milliseconds(200)) {
            lastProgress = clock::now();
            const double sec = total / m_plan.params.sampleRateHz;
            QMetaObject::invokeMethod(
                this, [this, sec, total] { emit progress(sec, total); },
                Qt::QueuedConnection);
        }
        if (targetSamples >= 0 && total >= targetSamples)
            break;
    }
    rx->stop();

    RecordingMetadata meta;
    if (!writeFailed && manual) {
        const auto tail = trimmer.flushStream();
        writeFailed = (!tail.empty() && !writer->write(tail)) || !writer->finalize();
        if (!writeFailed)
            meta = makeMeta(m_plan.outputPath, startedUtc, trimmer.outputRateHz(),
                            bandwidth, writer->samplesWritten());
    } else if (!writeFailed) {
        writeFailed = !finalizeSegment(0); // keep a segment left open at stop
    }

    QMetaObject::invokeMethod(
        this,
        [this, meta, manual, writeFailed] {
            m_running = false;
            if (writeFailed)
                emit errorOccurred(tr("Recording aborted: disk write failed"));
            emit finished(meta, manual && !writeFailed);
        },
        Qt::QueuedConnection);
}

} // namespace duality
