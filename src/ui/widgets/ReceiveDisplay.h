#pragma once

#include "core/Types.h"

#include <QElapsedTimer>
#include <QTimer>
#include <QWidget>

namespace duality {

// Passive receiver readout. The radio's meter uses the same frames as the FFT.
// No start request or threshold crossing is treated as a saved file.
class ReceiveDisplay final : public QWidget {
    Q_OBJECT
public:
    enum class State { NoReceiver, Ready, Monitoring, Recording, Active };
    explicit ReceiveDisplay(QWidget *parent = nullptr);

    QSize sizeHint() const override;
    State state() const { return m_state; }
    void setState(State state, const StreamParams &params);
    void suspendMeter();
    void setSpectrum(const QVector<float> &row);
    void showSaved(double seconds);
    bool showingReceipt() const;

protected:
    void paintEvent(QPaintEvent *) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    bool receiving() const;
    void updateAnimation();

    State m_state = State::NoReceiver;
    StreamParams m_params;
    QTimer m_timer;
    QElapsedTimer m_elapsed;
    QElapsedTimer m_saved;
    QString m_receipt;
    float m_level = 0;
};

} // namespace duality
