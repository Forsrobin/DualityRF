#pragma once

#include <QElapsedTimer>
#include <QWidget>

class QTimer;

namespace duality {

class ScanIndicator : public QWidget {
public:
    explicit ScanIndicator(QWidget *parent = nullptr);
    void setScanning(bool on);

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    QTimer *m_timer;
    QElapsedTimer m_elapsed;
    bool m_scanning = false;
};

} // namespace duality
