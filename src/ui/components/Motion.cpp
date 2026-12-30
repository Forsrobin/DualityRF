#include "ui/components/Motion.h"

#include <QPainter>
#include <QPropertyAnimation>
#include <QStackedWidget>

namespace duality::Motion {

namespace {
// Animate one frozen outgoing frame, never a live widget tree. It also
// intercepts taps during the short transition to avoid activating a control
// that is still covered by the previous page.
class Transition : public QWidget {
public:
    Transition(QWidget *host, const QPixmap &frame, int direction)
        : QWidget(host), m_frame(frame), m_direction(direction)
    {
        setGeometry(host->rect());
        m_motion.setStartValue(0.);
        m_motion.setEndValue(1.);
        m_motion.setDuration(160);
        m_motion.setEasingCurve(QEasingCurve::OutCubic);
        connect(&m_motion, &QVariantAnimation::valueChanged, this, [this] { update(); });
        connect(&m_motion, &QVariantAnimation::finished, this, &QObject::deleteLater);
        show();
        raise();
        m_motion.start();
    }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        const auto t = m_motion.currentValue().toReal();
        p.setOpacity(1. - t);
        p.drawPixmap(qRound(t * 24) * m_direction, 0, m_frame);
    }

private:
    QVariantAnimation m_motion;
    QPixmap m_frame;
    int m_direction;
};
} // namespace

void switchPage(QStackedWidget *stack, QWidget *target, bool back)
{
    if (!target || target == stack->currentWidget())
        return;
    auto *previous = stack->currentWidget();
    const QPixmap frame = previous && previous->isVisible() ? previous->grab() : QPixmap();
    // currentChanged and all leave/stop handlers must run synchronously.
    stack->setCurrentWidget(target);
    if (!frame.isNull())
        new Transition(stack, frame, back ? 1 : -1);
}

void slideIn(QWidget *widget, int distance)
{
    auto *animation = new QPropertyAnimation(widget, "pos", widget);
    animation->setDuration(150);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    animation->setStartValue(widget->pos() + QPoint(0, distance));
    animation->setEndValue(widget->pos());
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

} // namespace duality::Motion
