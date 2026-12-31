#pragma once

#include "core/Types.h"
#include "sdr/DeviceInfo.h"

#include <QWidget>
#include <optional>

class QBoxLayout;
class QLabel;
class QPushButton;
class QScrollArea;

namespace duality {

class DeviceManager;
class DeviceSection;
class ScanIndicator;

class DevicesProgram : public QWidget {
    Q_OBJECT
public:
    explicit DevicesProgram(DeviceManager *manager, QWidget *parent = nullptr);

    std::optional<DeviceInfo> selectedRx() const;
    std::optional<DeviceInfo> selectedTx() const;
    RxCorrections rxCorrections() const { return m_corrections; }

    void focusReceiver();
    void focusTransmitter();

signals:
    void selectionChanged();

private:
    void showScan(bool scanning);
    void onDevicesChanged(const QVector<DeviceInfo> &devices);

    RxCorrections m_corrections;
    QBoxLayout *m_scanLayout;
    ScanIndicator *m_scan;
    QLabel *m_title;
    QLabel *m_hint;
    QPushButton *m_scanButton;
    QScrollArea *m_scroll;
    DeviceSection *m_rx;
    DeviceSection *m_tx;
    int m_count = 0;
    bool m_scanned = false;
};

} // namespace duality
