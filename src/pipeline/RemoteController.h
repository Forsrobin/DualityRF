#pragma once

#include "pipeline/AutoCaptureTrigger.h"
#include "pipeline/PlaybackPipeline.h"
#include "storage/RemoteStore.h"

namespace duality {

// Main-thread owner of one learning or playback operation. A new pipeline
// per operation keeps delayed worker events scoped to the original button.
class RemoteController : public QObject {
    Q_OBJECT
public:
    enum class State { Idle, Listening, Recording, Playing };
    explicit RemoteController(const QString &dataRoot = SessionStore::defaultDataRoot());
    ~RemoteController() override;
    const RemoteStore &store() const { return m_store; }
    State state() const { return m_state; }
    int activeKey() const { return m_key; }

    void learn(int index, const QString &name, std::shared_ptr<ISDRDevice> device,
               const StreamParams &params, const RxCorrections &corrections,
               double halfWidthHz, double thresholdDb, double hangTimeMs);
    void play(int index, std::shared_ptr<ISDRDevice> device, double gainDb);
    void stop();
    bool rename(int index, const QString &name);
    bool clear(int index);

signals:
    void stateChanged();
    void spectrumReady(const QVector<float> &row);
    void saved(int index);
    void errorOccurred(const QString &message);

private:
    void fail(const QString &message);
    void release();

    RemoteStore m_store;
    State m_state = State::Idle;
    int m_key = -1;
    QString m_pending;
    AutoCaptureTrigger m_trigger;
    CapturePipeline *m_rx = nullptr;
    PlaybackPipeline *m_tx = nullptr;
};

} // namespace duality
