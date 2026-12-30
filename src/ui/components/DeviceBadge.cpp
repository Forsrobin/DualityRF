#include "ui/components/DeviceBadge.h"
#include "ui/Theme.h"

#include <QPainter>

namespace duality {

DeviceBadge::DeviceBadge(Direction direction, QWidget *parent)
    : QAbstractButton(parent), m_direction(direction)
{
    setText(direction == Direction::Tx ? QStringLiteral("TX") : QStringLiteral("RX"));
    setCursor(Qt::PointingHandCursor);
    setMinimumSize(44, 30);
    setDeviceName({});
}

void DeviceBadge::setDeviceName(const QString &name)
{
    m_name = name;
    setToolTip(name.isEmpty() ? tr("Select %1 device").arg(text()) : name);
    setAccessibleName(tr("%1 device · %2").arg(text(), name.isEmpty() ? tr("None") : name));
    updateGeometry();
    update();
}

QSize DeviceBadge::sizeHint() const
{
    return {m_name.isEmpty() ? 46 : 79, 32};
}

void DeviceBadge::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const auto &color = m_direction == Direction::Rx ? Theme::rx : Theme::tx;
    const bool wide = width() > 95;
    const int left = wide ? 9 : 3;
    const int y = height() / 2;
    p.fillRect(rect(), isDown() ? Theme::edge : Theme::panel);
    p.setFont(Theme::display(12));
    p.setPen(color);
    p.drawText(QRect(left, 0, 20, height()), Qt::AlignCenter, text());
    p.setFont(Theme::mono(11));
    p.setPen(m_name.isEmpty() ? Theme::muted : Theme::paper);
    const QString label = m_name.isEmpty() ? (wide ? tr("No device") : tr("—")) : m_name;
    const QRect field(left + 25, 0, width() - left - (wide ? 49 : 26), height());
    p.drawText(field, Qt::AlignLeft | Qt::AlignVCenter,
               p.fontMetrics().elidedText(label, Qt::ElideRight, field.width()));
    if (wide) {
        p.setPen(QPen(Theme::muted, 1.5));
        p.drawPolyline(QPolygon{{width() - 18, y - 2}, {width() - 14, y + 2}, {width() - 10, y - 2}});
    }
}

} // namespace duality
