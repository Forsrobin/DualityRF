#include "pipeline/RemoteController.h"
#include "dsp/SpectrumProcessor.h"

#include <QFile>

namespace duality {

RemoteController::RemoteController(const QString &dataRoot) : m_store(dataRoot) {}
RemoteController::~RemoteController() { release(); }

void RemoteController::learn(int index, const QString &name, std::shared_ptr<ISDRDevice> device,
                             const StreamParams &params, const RxCorrections &corrections,
                             double halfWidthHz, double thresholdDb, double hangTimeMs)
{
    if (m_state != State::Idle)
        return;
    m_pending = m_store.nextPath(index);
    if (m_pending.isEmpty()) {
        emit errorOccurred(tr("Cannot create remote recording"));
        return;
    }
    CapturePipeline::Plan plan;
    plan.params = params;
    plan.corrections = corrections;
    plan.captureRangeHz = halfWidthHz;
    m_trigger.configure(plan, thresholdDb, hangTimeMs);
    auto *spectrum = new SpectrumProcessor;
    auto *rx = new CapturePipeline(spectrum, this);
    spectrum->setParent(rx);
    m_rx = rx;
    m_key = index;
    m_state = State::Listening;

    // Scope queued frames to this pipeline's lifetime, including on a quick restart.
    connect(spectrum, &SpectrumProcessor::spectrumReady, rx, [this, rx](const auto &row) {
        if (m_rx == rx)
            emit spectrumReady(row);
    });
    connect(spectrum, &SpectrumProcessor::detectionRowReady, rx, [this, rx](const auto &row) {
        if (m_rx != rx)
            return;
        switch (m_trigger.update(row)) {
        case AutoCaptureTrigger::Action::Begin:
            rx->beginSegment(m_pending);
            m_state = State::Recording;
            emit stateChanged();
            break;
        case AutoCaptureTrigger::Action::End:
            rx->endSegment(m_trigger.trailingSamples());
            break;
        case AutoCaptureTrigger::Action::None:
            break;
        }
    });
    connect(rx, &CapturePipeline::segmentDiscarded, this, [this] {
        m_trigger.rearm();
        m_state = State::Listening;
        emit stateChanged();
    });
    connect(rx, &CapturePipeline::segmentFinished, this, [this, index, name](const auto &meta) {
        if (!m_store.save(index, name, meta)) {
            fail(tr("Could not save this key"));
            return;
        }
        m_pending.clear();
        stop();
        emit saved(index);
    });
    connect(rx, &CapturePipeline::errorOccurred, this, &RemoteController::fail);
    if (rx->start(std::move(device), plan))
        emit stateChanged();
}

void RemoteController::play(int index, std::shared_ptr<ISDRDevice> device, double gainDb)
{
    if (m_state != State::Idle)
        return;
    const auto key = m_store.load(index);
    if (!key) {
        emit errorOccurred(tr("Recording unavailable. Learn this key again."));
        return;
    }
    PlaybackPipeline::Params params;
    params.stream.frequencyHz = key->recording.frequencyHz;
    params.stream.sampleRateHz = key->recording.sampleRateHz;
    params.stream.gainDb = gainDb;
    params.format = key->recording.format;
    params.repeat = false;
    params.speed = 1.0;
    m_key = index;
    m_state = State::Playing;
    m_tx = new PlaybackPipeline(this);
    connect(m_tx, &PlaybackPipeline::finished, this, &RemoteController::stop);
    connect(m_tx, &PlaybackPipeline::errorOccurred, this, &RemoteController::fail);
    if (m_tx->start(std::move(device), key->path, params))
        emit stateChanged();
}

void RemoteController::release()
{
    if (m_rx) {
        // stop() finalizes an open segment. Disconnect first and discard that
        // file on cancellation, even if its completion is already queued.
        m_rx->disconnect(this);
        m_rx->stop();
        m_rx->deleteLater();
        m_rx = nullptr;
        if (!m_pending.isEmpty())
            QFile::remove(m_pending);
        m_pending.clear();
    }
    if (m_tx) {
        m_tx->disconnect(this);
        m_tx->stop();
        m_tx->deleteLater();
        m_tx = nullptr;
    }
    m_key = -1;
    m_state = State::Idle;
}

void RemoteController::stop()
{
    if (m_state != State::Idle) {
        release();
        emit stateChanged();
    }
}

void RemoteController::fail(const QString &message)
{
    stop();
    emit errorOccurred(message);
}

bool RemoteController::rename(int index, const QString &name)
{
    return m_state == State::Idle && m_store.rename(index, name);
}

bool RemoteController::clear(int index)
{
    return m_state == State::Idle && m_store.clear(index);
}

} // namespace duality
