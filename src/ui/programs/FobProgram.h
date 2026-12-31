#pragma once

#include <QWidget>

class QButtonGroup;
class QStackedWidget;

namespace duality {

class CapturePanel;
class ReceiveDisplay;
class SessionList;
class SessionStore;
class SpectrumWidget;
class TransmissionNotice;
class TransmitPanel;
class WaterfallWidget;

class FobProgram : public QWidget {
    Q_OBJECT
public:
    explicit FobProgram(SessionStore *store, QWidget *parent = nullptr);

    CapturePanel *capturePanel() const { return m_capturePanel; }
    TransmitPanel *transmitPanel() const { return m_transmitPanel; }
    SessionList *sessionList() const { return m_sessionList; }
    SpectrumWidget *spectrumView() const { return m_spectrumView; }
    WaterfallWidget *waterfallView() const { return m_waterfallView; }
    ReceiveDisplay *receiveDisplay() const { return m_display; }
    void setDevicesAvailable(bool receiver, bool transmitter);

signals:
    void monitorRequested();
    void recordRequested();
    void stopRequested();

private:
    void updateIdle();
    void setRunning(bool running);
    void updateTxStatus();

    CapturePanel *m_capturePanel;
    TransmitPanel *m_transmitPanel;
    SessionList *m_sessionList;
    SpectrumWidget *m_spectrumView;
    WaterfallWidget *m_waterfallView;
    ReceiveDisplay *m_display;
    QButtonGroup *m_tabs;
    QStackedWidget *m_actions;
    TransmissionNotice *m_txStatus;
    bool m_hasReceiver = false;
    bool m_running = false;
    bool m_recordRequested = false;
};

} // namespace duality
