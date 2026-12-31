#pragma once

#include <QElapsedTimer>
#include <QWidget>

class QTimer;

namespace duality {

class ScanIndicator : public QWidget {
public:
    explicit ScanIndicator(QWidget *parent = nullptr);
    enum class State { Empty, Scanning, Ready };
    void setState(State state);

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    QTimer *m_timer;
    QElapsedTimer m_elapsed;
    State m_state = State::Ready;
};

} // namespace duality
