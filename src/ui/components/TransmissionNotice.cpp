#include "ui/components/TransmissionNotice.h"
#include "ui/Theme.h"

#include <QPainter>

namespace duality {

TransmissionNotice::TransmissionNotice(QWidget *parent) : QWidget(parent)
{
    setFixedHeight(Theme::kSpi ? 21 : 30);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setState(Tx::Locked, false);
}

void TransmissionNotice::setState(Tx tx, bool replayEnabled)
{
    m_tx = tx;
    m_replay = replayEnabled;
    m_replayText = m_replay ? tr("REPLAY ON") : tr("REPLAY OFF");
    if (warning())
        m_message = tr("Radio may transmit");
    else if (m_tx == Tx::Locked)
        m_message = tr("No transmitter selected");
    else
        m_message = tr("Transmission off");
    setAccessibleName(m_message + QStringLiteral(" · ") + m_replayText);
    update();
}

void TransmissionNotice::paintEvent(QPaintEvent *)
{
    using Theme::px;
    const QColor ink = warning() ? Theme::tx : Theme::muted;
    const int mid = height() / 2;
    const int split = width() - px(100);
    QPainter p(this);
    p.fillRect(rect(), warning() ? Theme::faded(Theme::tx, 38) : Theme::panel);
    p.fillRect(0, 0, 3, height(), warning() ? Theme::tx : Theme::edge);
    p.fillRect(split, mid - px(7), 1, px(14), Theme::faded(ink, 90));

    p.setRenderHint(QPainter::Antialiasing);
    p.save();
    p.translate(px(17), mid);
    p.setPen(QPen(ink, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    if (warning()) {
        p.setBrush(ink);
        p.drawPolygon(QPolygonF{{0, -7}, {7.5, 6}, {-7.5, 6}});
        p.setPen(QPen(Theme::base, 2, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(0, -2, 0, 1);
        p.drawPoint(0, 4);
    } else if (m_tx == Tx::Locked) {
        p.drawArc(QRectF(-3.5, -6.5, 7, 9), 0, 180 * 16);
        p.drawRoundedRect(QRectF(-5.5, -2, 11, 8), 1, 1);
    } else {
        p.drawEllipse(QPointF(), 6, 6);
        p.drawLine(-4, 4, 4, -4);
    }
    p.restore();

    p.setPen(ink);
    if (warning())
        p.setFont(Theme::display(px(13)));
    const QRect text(px(31), 0, split - px(36), height());
    p.drawText(text, Qt::AlignVCenter | Qt::AlignLeft,
               p.fontMetrics().elidedText(m_message, Qt::ElideRight, text.width()));

    const QColor lamp = m_replay ? Theme::tx : Theme::muted;
    p.setPen(QPen(lamp, 1.5));
    if (m_replay)
        p.setBrush(lamp);
    p.drawEllipse(QPointF(split + px(13), mid), 3.5, 3.5);
    p.setFont(Theme::display(px(12)));
    p.drawText(rect().adjusted(split + px(24), 0, 0, 0),
               Qt::AlignVCenter | Qt::AlignLeft, m_replayText);
}

} // namespace duality
