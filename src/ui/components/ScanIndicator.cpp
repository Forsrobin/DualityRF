#include "ui/components/ScanIndicator.h"
#include "ui/Theme.h"

#include <QPainter>
#include <QTimer>

namespace duality {

namespace {
constexpr int kPulseMs = 1200;
} // namespace

ScanIndicator::ScanIndicator(QWidget *parent)
    : QWidget(parent), m_timer(new QTimer(this))
{
    setObjectName("radioSweep");
    m_timer->setInterval(33);
    connect(m_timer, &QTimer::timeout, this, [this] {
        if (m_state == State::Empty && m_elapsed.elapsed() >= kPulseMs)
            m_timer->stop();
        update();
    });
}

void ScanIndicator::setState(State state)
{
    m_state = state;
    m_elapsed.start();
    if (state != State::Ready && isVisible())
        m_timer->start();
    else
        m_timer->stop();
    update();
}

void ScanIndicator::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    setState(m_state);
}

void ScanIndicator::hideEvent(QHideEvent *event)
{
    m_timer->stop();
    QWidget::hideEvent(event);
}

void ScanIndicator::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(width() / 2., height() / 2.);
    const qreal radius = qMin(width(), height()) / 2. - 2;
    const bool compact = radius < 40;
    const auto ink = m_state == State::Scanning ? Theme::rx : Theme::accent;
    const auto circle = [&](qreal r) { p.drawEllipse(QPointF(), r, r); };

    QRadialGradient glow(0, 0, radius);
    glow.setColorAt(0, Theme::faded(ink, 52));
    glow.setColorAt(1, Theme::scope);
    p.setBrush(glow);
    p.setPen(QPen(Theme::edge, 1));
    circle(radius);
    p.setBrush(Qt::NoBrush);
    if (!compact) {
        circle(radius * .72);
        circle(radius * .46);
        p.save();
        for (int i = 0; i < 48; ++i) {
            const bool major = i % 4 == 0;
            p.setPen(QPen(major ? ink : Theme::edge, major ? 2 : 1));
            p.drawLine(QPointF(0, -radius), QPointF(0, -radius + (major ? 7 : 4)));
            p.rotate(7.5);
        }
        p.restore();
    }

    if (m_state == State::Empty && m_timer->isActive()) {
        // A single pulse settles into the idle icon, even after a very fast scan.
        const qreal t = qMin(1., m_elapsed.elapsed() / double(kPulseMs));
        p.setPen(QPen(Theme::faded(ink, qRound(220 * (1 - t))), 2));
        circle(radius * (.35 + t * .65));
    } else if (m_state == State::Scanning) {
        p.save();
        p.rotate(360. * (m_elapsed.elapsed() % 1800) / 1800.);
        QConicalGradient sweep(0, 0, 90);
        sweep.setColorAt(0, Theme::faded(ink, 150));
        sweep.setColorAt(.32, Qt::transparent);
        sweep.setColorAt(1, Qt::transparent);
        p.setPen(Qt::NoPen);
        p.setBrush(sweep);
        circle(radius - 1);
        p.setPen(QPen(ink, 2));
        p.drawLine(QPointF(), QPointF(0, -radius));
        p.restore();
    }

    // Only the discovery state drives the sweep. The dial contains no signal data.
    p.scale(radius / 50., radius / 50.);
    p.setPen(QPen(ink, compact ? 4.5 : 2.5, Qt::SolidLine, Qt::RoundCap));
    p.drawPolyline(QPolygon{{-10, 17}, {0, -7}, {10, 17}});
    p.drawLine(-6, 9, 6, 9);
    p.setBrush(ink);
    p.drawEllipse(QPoint(0, -7), 3, 3);
    for (int r : {11, 18}) {
        for (int start : {-40, 140})
            p.drawArc(-r, -7 - r, 2 * r, 2 * r, start * 16, 80 * 16);
    }
}

} // namespace duality
