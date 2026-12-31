#pragma once

#include "core/Types.h"
#include "ui/panels/ICaptureControls.h"

#include <QWidget>

class QComboBox;
class QDoubleSpinBox;
class QPushButton;

namespace duality {

// Shared receiver and trigger settings. Capture provides a mode selector and
// RECORD/STOP button. Remote locks the form to auto and owns its action button.
class CaptureControlPanel : public QWidget, public ICaptureControls {
    Q_OBJECT
public:
    enum class Purpose { Capture, Remote };
    explicit CaptureControlPanel(QWidget *parent = nullptr, Purpose purpose = Purpose::Capture);

    StreamParams streamParams() const override;
    QString trigger() const override;
    double peakThresholdDb() const override;
    double captureRangeHz() const override;
    double hangTimeMs() const override;
    // No replay in this program.
    bool replayMode() const override { return false; }

    void setRunning(bool running) override;

signals:
    void recordRequested();
    void stopRequested();
    void paramsChanged();
    void peakThresholdChanged(double thresholdDb);

private:
    QDoubleSpinBox *m_frequency;
    QDoubleSpinBox *m_sampleRate;
    QDoubleSpinBox *m_bandwidth;
    QDoubleSpinBox *m_gain;
    QDoubleSpinBox *m_peakThreshold;
    QDoubleSpinBox *m_captureRange;
    QDoubleSpinBox *m_hangTime;
    QComboBox *m_mode;
    // Container holding the auto-only fields, hidden entirely in manual mode.
    QWidget *m_autoBox;
    QPushButton *m_recordButton;
    bool m_running = false;
};

} // namespace duality
