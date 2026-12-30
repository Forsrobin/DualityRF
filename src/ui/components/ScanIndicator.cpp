#include "ui/components/ScanIndicator.h"
#include "ui/Theme.h"

#include <QPainter>
#include <QTimer>
#include <cmath>

namespace duality {

ScanIndicator::ScanIndicator(QWidget *parent)
    : QWidget(parent), m_timer(new QTimer(this))
{
    setFixedHeight(12);
    m_timer->setInterval(33);
    connect(m_timer, &QTimer::timeout, this, [this] { update(); });
}

void ScanIndicator::setScanning(bool on)
{
    m_scanning = on;
    m_elapsed.start();
    if (on && isVisible())
        m_timer->start();
    else
        m_timer->stop();
    update();
}

void ScanIndicator::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (m_scanning)
        m_timer->start();
}

void ScanIndicator::hideEvent(QHideEvent *event)
{
    m_timer->stop();
    QWidget::hideEvent(event);
}

void ScanIndicator::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    constexpr int segments = 36;
    const auto pos = m_scanning ? (segments - 1) * (.5 - .5 * std::cos(m_elapsed.elapsed() * .004)) : -10;
    for (int i = 0; i < segments; ++i) {
        const int x = i * width() / segments;
        const QRect bar(x, 0, (i + 1) * width() / segments - x - 2, height());
        p.fillRect(bar, Theme::edge);
        QColor light = Theme::accent;
        light.setAlphaF(qMax(0., 1 - std::abs(i - pos) / 6));
        p.fillRect(bar, light);
    }
}

} // namespace duality
