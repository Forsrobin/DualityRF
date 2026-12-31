#include "ui/components/HazardButton.h"
#include "ui/components/Artwork.h"
#include "ui/Theme.h"

#include <QPainter>

namespace duality {

HazardButton::HazardButton(QWidget *parent) : QPushButton(parent)
{
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFixedHeight(Theme::px(36));
}

void HazardButton::setAlwaysHazard(bool on)
{
    m_alwaysHazard = on;
    update();
}

void HazardButton::paintEvent(QPaintEvent *event)
{
    if (!isEnabled() || (!isChecked() && !m_alwaysHazard)) {
        QPushButton::paintEvent(event);
        return;
    }
    QPainter p(this);
    const auto &ink = isDown() ? Theme::paper : isChecked() ? Theme::tx : Theme::accent;
    const int wing = width() / 4;
    p.fillRect(rect(), ink);
    Art::stripes(p, {0, 0, wing, height()}, Theme::base);
    Art::stripes(p, {width() - wing, 0, wing, height()}, Theme::base);
    p.setPen(Theme::base);
    p.setFont(Theme::display(Theme::px(15)));
    p.drawText(rect(), Qt::AlignCenter, text());
}

} // namespace duality
