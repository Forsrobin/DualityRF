#include "dsp/BandTrimmer.h"
#include "dsp/IdentifierScan.h"
#include "dsp/PeakDetector.h"
#include "dsp/RxConditioner.h"
#include "dsp/SpectrumAccumulator.h"
#include "dsp/SpectrumProcessor.h"
#include "pipeline/CapturePipeline.h"
#include "pipeline/RemoteController.h"
#include "sdr/IReceiver.h"
#include "sdr/ITransmitter.h"
#include "storage/IqFileReader.h"

#include <QElapsedTimer>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <functional>
#include <numbers>
#include <thread>
#include <vector>

using namespace duality;

namespace {
constexpr StreamParams kRadio{433.9e6, 2e6};
constexpr Range kRange{24e6, 1.76e9};
constexpr RxCorrections kAll{true, true, true};

Complex tone(double hz, std::size_t n)
{
    const double phase = 2 * std::numbers::pi * hz * n / kRadio.sampleRateHz;
    return {static_cast<float>(std::cos(phase)), static_cast<float>(std::sin(phase))};
}

// Coherent projection over an integer number of cycles. The live 2048-point
// FFT cannot resolve 500 Hz spacing at 2 MS/s.
double amplitude(std::span<const Complex> samples, double hz)
{
    std::complex<double> sum{};
    for (std::size_t n = 0; n < samples.size(); ++n)
        sum += samples[n] * std::conj(tone(hz, n));
    return std::abs(sum) / samples.size();
}

class SyntheticReceiver final : public ISDRDevice, public IReceiver {
public:
    static constexpr std::size_t blockSize = 2017;
    std::function<void(std::size_t)> onRead;
    const DeviceInfo &info() const override { return device; }
    IReceiver *receiver() override { return this; }
    ITransmitter *transmitter() override { return nullptr; }
    Range sampleRateRange() const override { return {1e6, 2.4e6}; }
    Range frequencyRange() const override { return kRange; }
    bool configure(const StreamParams &p) override
    {
        tuned = p;
        return true;
    }
    bool start() override { return true; }
    void stop() override {}
    std::size_t read(std::span<Complex> dst, long) override
    {
        const auto count = std::min(dst.size(), blockSize);
        for (auto &x : dst.first(count))
            x = Complex(0.07f, -0.02f) +
                0.3f * tone(kRadio.frequencyHz - tuned.frequencyHz, position++);
        if (onRead)
            onRead(position);
        return count;
    }

    DeviceInfo device;
    StreamParams tuned;
    std::size_t position = 0;
};

// Pace the synthetic input so the live FFT and quiet timer see a real burst.
// Short writes on playback exercise the pipeline's partial-buffer handling.
class RemoteRadio final : public ISDRDevice, public IReceiver, public ITransmitter {
public:
    const DeviceInfo &info() const override { return device; }
    IReceiver *receiver() override { return this; }
    ITransmitter *transmitter() override { return this; }
    Range sampleRateRange() const override { return {1e6, 2.4e6}; }
    Range frequencyRange() const override { return kRange; }
    bool configure(const StreamParams &p) override
    {
        tuned = p;
        return true;
    }
    bool start() override { return true; }
    void stop() override {}
    std::size_t read(std::span<Complex> dst, long) override
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(6));
        const bool on = signalOn.load();
        for (auto &x : dst)
            x = on ? 0.4f * tone(15625., position++) : Complex{};
        return dst.size();
    }
    std::size_t write(std::span<const Complex> src, long) override
    {
        const auto count = std::min<std::size_t>(src.size(), 1093);
        sent += count;
        return count;
    }

    DeviceInfo device;
    StreamParams tuned;
    std::atomic<bool> signalOn{true};
    std::size_t position = 0;
    qint64 sent = 0;
};
} // namespace

class RxTest : public QObject {
    Q_OBJECT
private slots:
    void identifierScan()
    {
        using namespace std::chrono_literals;
        using State = IdentifierScan::State;
        const auto start = IdentifierScan::Clock::now();
        IdentifierScan scan;
        QVector<float> frame(2048, -90.f);
        frame[1024] = -20.f;
        scan.observe(frame, start);
        QVERIFY(!scan.peak());
        scan.start(kRadio, -20.f);
        scan.observe(frame, start);
        QCOMPARE(scan.state(), State::Searching);
        QCOMPARE(scan.peak()->frequencyHz, kRadio.frequencyHz);
        QCOMPARE(scan.peak()->powerDb, -20.f);
        scan.observe(QVector<float>(2048, powerToDb(0.)), start + 10ms);
        QCOMPARE(scan.state(), State::Searching);
        QVERIFY(!scan.peak());

        frame[768] = -16.f;
        scan.observe(frame, start + 30ms);
        QCOMPARE(scan.state(), State::Collecting);
        QCOMPARE(scan.peak()->frequencyHz, kRadio.frequencyHz - 250000.);
        frame.fill(-90.f);
        scan.observe(frame, start + 205ms);
        QCOMPARE(scan.state(), State::Collecting);
        QCOMPARE(scan.trace()[768], -90.f);
        QCOMPARE(scan.envelope()[768], -16.f);
        frame[1152] = frame[1153] = -9.f;
        scan.observe(frame, start + 210ms);
        QCOMPARE(scan.peak()->frequencyHz, kRadio.frequencyHz + 125000.);
        frame.fill(-90.f);
        scan.observe(frame, start + 409ms);
        QCOMPARE(scan.state(), State::Collecting);
        scan.observe(QVector<float>(2048, powerToDb(0.)), start + 410ms);
        QCOMPARE(scan.state(), State::Locked);
        QCOMPARE(scan.trace()[768], -16.f);
        QCOMPARE(scan.trace()[1152], -9.f);
        QCOMPARE(scan.peak()->powerDb, -9.f);
        QCOMPARE(scan.peak()->frequencyHz, kRadio.frequencyHz + 128.5 * kRadio.sampleRateHz / 2048.);
        frame[1024] = -5.f;
        scan.observe(frame, start + 1s);
        QCOMPARE(scan.peak()->powerDb, -9.f);
        scan.reset();
        QVERIFY(!scan.peak() && scan.trace().isEmpty() && scan.envelope().isEmpty());
        scan.observe(frame, start + 2s);
        scan.observe(frame, start + 5s);
        QCOMPARE(scan.state(), State::Locked);
        QCOMPARE(scan.peak()->frequencyHz, kRadio.frequencyHz);
        scan.stop();
        QCOMPARE(scan.state(), State::Idle);
        QVERIFY(!scan.peak());
    }

    void autoTrigger()
    {
        using namespace std::chrono_literals;
        using Action = AutoCaptureTrigger::Action;
        AutoCaptureTrigger trigger;
        CapturePipeline::Plan plan;
        plan.params = kRadio;
        plan.captureRangeHz = 40000.;
        trigger.configure(plan, -30., 250.);
        QCOMPARE(plan.trigger, "auto");
        QCOMPARE(plan.preRollSamples, 200000);
        QCOMPARE(plan.minSegmentSamples, 300000);

        const auto t = AutoCaptureTrigger::Clock::now();
        QVector<float> frame(2048, -90.f);
        frame[1500] = -12.f; // out of band
        frame[1024] = -35.f;
        QCOMPARE(trigger.update(frame, t), Action::None);
        frame[1024] = -20.f;
        QCOMPARE(trigger.update(frame, t + 10ms), Action::Begin);
        frame[1024] = -35.f; // hysteresis keeps the capture open
        QCOMPARE(trigger.update(frame, t + 200ms), Action::None);
        frame[1024] = -90.f;
        QCOMPARE(trigger.update(frame, t + 449ms), Action::None);
        QCOMPARE(trigger.update(frame, t + 450ms), Action::End);
        QCOMPARE(trigger.trailingSamples(), 300000);
        frame[1024] = -20.f;
        QCOMPARE(trigger.update(frame, t + 500ms), Action::None);
        trigger.rearm();
        QCOMPARE(trigger.update(frame, t + 510ms), Action::Begin);
    }

    void remoteKeys()
    {
        using State = RemoteController::State;
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        const auto radio = std::make_shared<RemoteRadio>();
        const int index = 1;
        RemoteController remote(folder.path());
        QSignalSpy saved(&remote, &RemoteController::saved);
        QSignalSpy errors(&remote, &RemoteController::errorOccurred);
        const auto learn = [&] {
            radio->signalOn = true;
            remote.learn(index, "Lamp", radio, kRadio, {}, 40000., -25., 250.);
        };
        learn();
        QTRY_COMPARE_WITH_TIMEOUT(remote.state(), State::Recording, 3000);
        QCOMPARE(remote.activeKey(), index);
        QTest::qWait(300);
        radio->signalOn = false;
        QTRY_COMPARE_WITH_TIMEOUT(saved.size(), 1, 4000);
        QCOMPARE(saved.first().first().toInt(), index);
        QCOMPARE(remote.state(), State::Idle);
        const auto original = remote.store().load(index);
        QVERIFY(original);
        QCOMPARE(original->name, "Lamp");
        QCOMPARE(original->recording.trigger, "auto");
        QCOMPARE(original->recording.frequencyHz, kRadio.frequencyHz);
        QCOMPARE(original->recording.sampleRateHz, kRadio.sampleRateHz);
        QVERIFY(!remote.store().load(0));
        QVERIFY(!QFileInfo::exists(folder.filePath("Sessions")));
        QVERIFY(remote.rename(index, "Desk lamp"));

        // Cancel while the writer has enough samples to commit a segment.
        const auto pending = remote.store().nextPath(index);
        QVERIFY(pending != original->path);
        learn();
        QTRY_COMPARE_WITH_TIMEOUT(remote.state(), State::Recording, 3000);
        QVERIFY(!remote.clear(index));
        QTest::qWait(250);
        remote.stop();
        QCoreApplication::processEvents();
        QCOMPARE(remote.state(), State::Idle);
        QCOMPARE(saved.size(), 1);
        QVERIFY(!QFileInfo::exists(pending));
        QCOMPARE(radio->sent, 0);
        QCOMPARE(errors.size(), 0);

        RemoteController restored(folder.path());
        const auto key = restored.store().load(index);
        QVERIFY(key);
        QCOMPARE(key->name, "Desk lamp");
        QCOMPARE(key->path, original->path);
        QSignalSpy failures(&restored, &RemoteController::errorOccurred);
        restored.play(index, nullptr, 26.);
        QCOMPARE(failures.size(), 1);
        QCOMPARE(restored.state(), State::Idle);
        restored.play(index, radio, 26.);
        QCOMPARE(restored.state(), State::Playing);
        restored.play(index, radio, 40.); // ignore a second tap while playing
        QVERIFY(!restored.rename(index, "Other"));
        QTRY_COMPARE_WITH_TIMEOUT(restored.state(), State::Idle, 4000);
        QCOMPARE(failures.size(), 1);
        QCOMPARE(radio->tuned.frequencyHz, key->recording.frequencyHz);
        QCOMPARE(radio->tuned.sampleRateHz, key->recording.sampleRateHz);
        QCOMPARE(radio->tuned.gainDb, 26.);
        QCOMPARE(radio->sent, key->recording.samples);

        // Stopping and immediately starting another operation must not let a
        // queued completion from the first one cancel the second.
        restored.play(index, radio, 15.);
        restored.stop();
        QCOMPARE(restored.state(), State::Idle);
        const auto sentBeforeRestart = radio->sent;
        restored.play(index, radio, 20.);
        QTRY_COMPARE_WITH_TIMEOUT(restored.state(), State::Idle, 4000);
        QCOMPARE(radio->sent - sentBeforeRestart, key->recording.samples);

        // Only a valid, complete replacement may retire the first file.
        RemoteStore store(folder.path());
        auto metadata = key->recording;
        metadata.file = QFileInfo(pending).fileName();
        QVERIFY(!store.save(index, "Fan", metadata));
        QVERIFY(QFile::copy(key->path, pending));
        QVERIFY(store.save(index, "Fan", metadata));
        QVERIFY(!QFileInfo::exists(key->path));
        QVERIFY(store.load(index));
        QVERIFY(QFile::resize(pending, 10));
        QVERIFY(!store.load(index));
        restored.play(index, radio, 26.);
        QCOMPARE(failures.size(), 2);
        QCOMPARE(restored.state(), State::Idle);
        QVERIFY(restored.clear(index));
        QVERIFY(!QFileInfo::exists(pending));
        QVERIFY(!store.load(index));
    }

    void streamingFilterMatchesCentredFir()
    {
        std::vector<Complex> data(8631);
        for (std::size_t n = 0; n < data.size(); ++n)
            data[n] = 0.5f * tone(500, n) + 0.2f * tone(-215000, n);
        for (const double range : {0., 1000., 40000., 50000., 420000.}) {
            BandTrimmer filter(kRadio.sampleRateHz, range);
            for (const std::size_t length : {8631u, 37u, 4095u, 0u}) {
                auto input = std::span(data).first(length);
                const auto expected = filter.process(input);
                std::vector<Complex> streamed;
                while (!input.empty()) {
                    const auto block = input.first(std::min<std::size_t>(379, input.size()));
                    const auto out = filter.processStream(block);
                    streamed.insert(streamed.end(), out.begin(), out.end());
                    input = input.subspan(block.size());
                }
                const auto tail = filter.flushStream();
                streamed.insert(streamed.end(), tail.begin(), tail.end());
                QCOMPARE(streamed.size(), length);
                for (std::size_t i = 0; i < length; ++i)
                    QVERIFY(std::abs(streamed[i] - expected[i]) < 0.00001f);
            }
        }
    }

    void autoSegments()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        SpectrumProcessor spectrum;
        CapturePipeline capture(&spectrum);
        auto device = std::make_shared<SyntheticReceiver>();
        CapturePipeline::Plan plan;
        plan.params = kRadio;
        plan.trigger = "auto";
        plan.captureRangeHz = 50000;
        plan.preRollSamples = 200000;
        plan.minSegmentSamples = 300000;
        plan.corrections.offsetTuning = true;
        plan.durationSec = 2;
        const auto first = folder.filePath("first.iq");
        const auto second = folder.filePath("next.iq");
        const auto shortPath = folder.filePath("short.iq");
        constexpr auto block = SyntheticReceiver::blockSize;
        constexpr qint64 drop = 499997;
        bool publishedEarly = false;
        QElapsedTimer closing;
        qint64 closeMs = -1;
        // Commands issued during a read take effect before the next block.
        // Use exact sample boundaries, independent of host scheduling speed.
        device->onRead = [&](std::size_t n) {
            if (n == 100 * block)
                capture.beginSegment(shortPath);
            if (n == 110 * block)
                capture.endSegment();
            if (n == 220 * block)
                capture.beginSegment(first);
            if (n == 1500 * block) {
                publishedEarly = QFile::exists(first);
                closing.start();
                capture.endSegment(drop);
            }
            if (n == 1501 * block)
                closeMs = closing.elapsed(); // RX has already resumed
            if (n == 1650 * block)
                capture.beginSegment(second); // finalized at stop
        };
        QSignalSpy saved(&capture, &CapturePipeline::segmentFinished);
        QSignalSpy discarded(&capture, &CapturePipeline::segmentDiscarded);
        QSignalSpy finished(&capture, &CapturePipeline::finished);
        QSignalSpy errors(&capture, &CapturePipeline::errorOccurred);
        QVERIFY(capture.start(device, plan));
        QTRY_COMPARE_WITH_TIMEOUT(finished.size(), 1, 30000);
        capture.stop();
        QCOMPARE(errors.size(), 0);
        QVERIFY(!publishedEarly);
        QVERIFY2(closeMs >= 0 && closeMs < 500, qPrintable(QString::number(closeMs)));
        QCOMPARE(discarded.size(), 1);
        QVERIFY(!QFile::exists(shortPath));
        QCOMPARE(saved.size(), 2);
        const auto a = saved.at(0).at(0).value<RecordingMetadata>();
        const auto b = saved.at(1).at(0).value<RecordingMetadata>();
        QCOMPARE(a.samples, qint64(1280 * block) + plan.preRollSamples - drop);
        QCOMPARE(b.samples, 4000000 - qint64(1650 * block) + plan.preRollSamples);
        QCOMPARE(a.sampleRateHz, kRadio.sampleRateHz);
        QCOMPARE(a.bandwidthHz, 100000.);
        QCOMPARE(a.trigger, QString("auto"));
        QCOMPARE(QFileInfo(first).size(), a.samples * 4);
        QCOMPARE(QFileInfo(second).size(), b.samples * 4);
        const auto data = IqFileReader::readAll(first, a.format);
        QCOMPARE(qint64(data.size()), a.samples);
        QVERIFY(std::abs(amplitude(std::span(data).last(80000), 0) - 0.3) < 0.001);
    }

    void autoWriteFailure()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        SpectrumProcessor spectrum;
        CapturePipeline capture(&spectrum);
        auto device = std::make_shared<SyntheticReceiver>();
        CapturePipeline::Plan plan;
        plan.params = kRadio;
        plan.trigger = "auto";
        const auto missing = folder.filePath("missing/failed.iq");
        device->onRead = [&](std::size_t n) {
            if (n == SyntheticReceiver::blockSize)
                capture.beginSegment(missing);
        };
        QSignalSpy saved(&capture, &CapturePipeline::segmentFinished);
        QSignalSpy errors(&capture, &CapturePipeline::errorOccurred);
        QVERIFY(capture.start(device, plan));
        QTRY_COMPARE(errors.size(), 1);
        capture.stop();
        QCOMPARE(saved.size(), 0);
        QVERIFY(!QFile::exists(missing));
    }

    void bypassAndTuning()
    {
        const RxCorrections off{false, false, false};
        const auto hw = receiverTuning(kRadio, off, {});
        QVERIFY(hw);
        QCOMPARE(hw->frequencyHz, kRadio.frequencyHz);
        std::vector<Complex> input{{0.4f, -0.2f}, {-0.1f, 0.3f}};
        const auto original = input;
        RxConditioner(kRadio, off, *hw).process(input);
        QVERIFY(input == original);

        auto narrow = kRadio;
        narrow.bandwidthHz = 40000;
        const auto shifted = receiverTuning(narrow, kAll, kRange);
        QVERIFY(shifted);
        QCOMPARE(shifted->frequencyHz, kRadio.frequencyHz + 125000);
        QCOMPARE(shifted->bandwidthHz, 290000.);
        QVERIFY(!receiverTuning(kRadio, kAll, {433.89e6, 433.91e6}));
        narrow.sampleRateHz = 0;
        QVERIFY(!receiverTuning(narrow, kAll, {}));
    }

    void dcAndNearbySignals()
    {
        std::vector<Complex> data(400000);
        for (std::size_t i = 0; i < data.size(); ++i)
            data[i] = Complex(0.1f, -0.1f) + 0.2f * tone(500, i) +
                      0.15f * tone(-1000, i) + 0.1f * tone(2000, i);
        RxConditioner(kRadio, {}, kRadio).process(data);
        const auto tail = std::span(data).last(200000);
        QVERIFY(amplitude(tail, 0) < 1e-5);
        QVERIFY(std::abs(amplitude(tail, 500) - 0.2) < 0.001);
        QVERIFY(std::abs(amplitude(tail, -1000) - 0.15) < 0.001);
        QVERIFY(std::abs(amplitude(tail, 2000) - 0.1) < 0.001);
    }

    void steadyBiasDoesNotTrigger()
    {
        PeakDetector detector;
        detector.setAxis(kRadio.frequencyHz, kRadio.sampleRateHz);
        SpectrumAccumulator fft(SpectrumProcessor::Config{}.fftSize);
        const auto triggered = [&](std::span<const Complex> samples) {
            fft.reset();
            fft.process(samples);
            return detector.signalPresent(fft.averageDb(), kRadio.frequencyHz, 40000);
        };
        const Complex bias(0.1f, 0.03f);
        std::vector<Complex> data(16384, bias);
        QVERIFY(triggered(data));
        RxConditioner filter(kRadio, {}, kRadio);
        filter.process(data);
        QVERIFY(!triggered(data));
        for (std::size_t n = 0; n < data.size(); ++n)
            data[n] = bias + 0.2f * tone(2000, n);
        filter.process(data);
        QVERIFY(triggered(data));
    }

    void iqImageRejection()
    {
        RxConditioner filter(kRadio, {false, true, false}, kRadio);
        std::vector<Complex> data(40000);
        for (int interval = 0; interval < 40; ++interval) {
            for (std::size_t n = 0; n < data.size(); ++n) {
                const Complex x = 0.4f * tone(12500, n);
                data[n] = {x.real(), 0.85f * x.imag() + 0.12f * x.real()};
            }
            if (!interval)
                QVERIFY(amplitude(data, -12500) > 0.03);
            filter.process(data);
        }
        QVERIFY(amplitude(data, -12500) < 0.0001);
        QVERIFY(std::abs(amplitude(data, 12500) - 0.4) < 0.0001);
        for (const auto value : {Complex{}, Complex(0.2f, 0.2f)}) {
            std::fill(data.begin(), data.end(), value);
            filter.process(data);
            QVERIFY(std::isfinite(std::norm(data.back())));
        }
    }

    void translationAndContinuity()
    {
        for (const int sign : {1, -1}) {
            const Range range = sign > 0 ? kRange : Range{24e6, kRadio.frequencyHz};
            const auto hw = receiverTuning(kRadio, kAll, range);
            QVERIFY(hw);
            const double shift = hw->frequencyHz - kRadio.frequencyHz;
            QCOMPARE(shift, sign * 125000.);
            std::vector<Complex> data(400000);
            for (std::size_t i = 0; i < data.size(); ++i) {
                data[i] = Complex(0.04f, 0.02f) + 0.25f * tone(-shift, i) +
                          0.1f * tone(500 - shift, i) + 0.25f * tone(sign * 950000, i);
            }
            auto split = data;
            RxConditioner(kRadio, kAll, *hw).process(data);
            RxConditioner filter(kRadio, kAll, *hw);
            std::span rest(split);
            while (!rest.empty()) {
                const auto block = rest.first(std::min<std::size_t>(rest.size(), 997));
                filter.process(block);
                rest = rest.subspan(block.size());
            }
            QVERIFY(data == split);
            const auto tail = std::span(data).last(200000);
            QVERIFY(std::abs(amplitude(tail, 0) - 0.25) < 0.002);
            QVERIFY(std::abs(amplitude(tail, 500) - 0.1) < 0.002);
            QVERIFY(amplitude(tail, shift) < 0.0001);
            QVERIFY(amplitude(tail, -sign * 925000) < 0.001);
        }
    }

    void captureAndMetadata()
    {
        QTemporaryDir folder;
        QVERIFY(folder.isValid());
        SpectrumProcessor spectrum;
        CapturePipeline capture(&spectrum);
        auto device = std::make_shared<SyntheticReceiver>();
        CapturePipeline::Plan plan;
        plan.params = kRadio;
        plan.corrections = kAll;
        plan.durationSec = 0.1;
        plan.outputPath = folder.filePath("capture.iq");
        QSignalSpy finished(&capture, &CapturePipeline::finished);
        QVERIFY(capture.start(device, plan));
        QTRY_COMPARE(finished.size(), 1);
        capture.stop();
        QCOMPARE(device->tuned.frequencyHz, kRadio.frequencyHz + 125000);
        const auto meta = finished.first().at(0).value<RecordingMetadata>();
        const auto saved = RecordingMetadata::fromJson(meta.toJson());
        QVERIFY(saved.dcRemoved && saved.iqBalanced);
        QCOMPARE(saved.rxOffsetHz, 125000.);
        QCOMPARE(saved.frequencyHz, kRadio.frequencyHz);
        QCOMPARE(saved.sampleRateHz, kRadio.sampleRateHz);
        QCOMPARE(saved.samples, 200000);
        const auto data = IqFileReader::readAll(plan.outputPath, saved.format);
        QCOMPARE(data.size(), 200000u);
        const auto tail = std::span(data).last(80000);
        QVERIFY(std::abs(amplitude(tail, 0) - 0.3) < 0.001);
        QVERIFY(amplitude(tail, 125000) < 0.0001);
        const auto legacy = RecordingMetadata::fromJson({});
        QVERIFY(!legacy.dcRemoved && !legacy.iqBalanced);
        QCOMPARE(legacy.rxOffsetHz, 0.);
    }
};

QTEST_GUILESS_MAIN(RxTest)
#include "RxTest.moc"
