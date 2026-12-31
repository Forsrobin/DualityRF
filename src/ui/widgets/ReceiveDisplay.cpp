#include "ui/widgets/ReceiveDisplay.h"
#include "ui/Theme.h"

#include <QPainter>

#include <algorithm>
#include <cmath>

namespace duality {
namespace {

constexpr int kReceiptMs = 1800;

// Draw in a local 120-unit dial. The arcs sweep in towards the antenna,
// independently of the level meter, which only moves on incoming FFT frames.
void drawReceiver(QPainter &p, const QRectF &bounds, const QColor &ink,
                  qreal phase, float level, int receiptAge)
{
    p.save();
    p.translate(bounds.center());
    const qreal scale = qMin(bounds.width(), bounds.height()) / 120.;
    p.scale(scale, scale);

    const bool saved = receiptAge >= 0;
    QRadialGradient light(0, 0, 60);
    light.setColorAt(0, Theme::faded(ink, saved ? 150 : 78));
    light.setColorAt(1, Theme::faded(ink, 0));
    p.setBrush(light);
    p.setPen(QPen(Theme::faded(ink, 68), 1));
    p.drawEllipse(QPointF(), 51, 51);
    p.setBrush(Qt::NoBrush);
    if (saved && receiptAge < 600) {
        const qreal t = receiptAge / 600.;
        const qreal radius = 23 + 34 * t;
        p.setPen(QPen(Theme::faded(ink, qRound(255 * (1 - t))), 2.5));
        p.drawEllipse(QPointF(), radius, radius);
    }
    p.save();
    for (int i = 0; i < 48; ++i) {
        const bool major = i % 6 == 0;
        p.setPen(QPen(major ? ink : Theme::edge, major ? 1.8 : 1));
        p.drawLine(0, -57, 0, major ? -51 : -55);
        p.rotate(7.5);
    }
    p.restore();

    for (int i = 0; i < 4; ++i) {
        const int radius = 9 + i * 7;
        const qreal glow = phase < 0 ? 0 : qMax(0., 1. - std::abs(phase * 6 + i - 4));
        p.setPen(QPen(Theme::faded(ink, 90 + int(165 * glow)), 2.4,
                      Qt::SolidLine, Qt::RoundCap));
        p.drawArc(QRectF(-11 - radius, -30 - radius, radius * 2, radius * 2),
                  -27 * 16, 54 * 16);
    }

    p.setBrush(Theme::panel);
    p.setPen(QPen(ink, 1.7));
    p.drawRoundedRect(QRectF(-16, -39, 5, 28), 2, 2);
    p.drawRoundedRect(QRectF(6, -17, 10, 7), 1, 1);
    p.drawRoundedRect(QRectF(-21, -12, 42, 48), 5, 5);
    p.setBrush(Theme::scope);
    p.setPen(QPen(Theme::faded(ink, 130), 1));
    p.drawRoundedRect(QRectF(-16, -6, 32, 19), 2, 2);
    if (saved) {
        p.setPen(QPen(ink, 2.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPolyline(QPolygonF{{-7, 3}, {-2, 8}, {7, -1}});
    } else {
        for (int i = 0; i < 8; ++i) {
            const qreal h = 3 + i * 1.3;
            p.fillRect(QRectF(-13.5 + i * 3.5, 10 - h, 2.5, h),
                       level * 8 > i ? ink : Theme::edge);
        }
    }
    p.setPen(QPen(Theme::muted, 1.6, Qt::SolidLine, Qt::RoundCap));
    for (int y : {20, 24, 28})
        p.drawLine(-12, y, 3, y);
    p.setBrush(ink);
    p.setPen(Qt::NoPen);
    p.drawEllipse(QPointF(11, 24), 2.8, 2.8);
    p.restore();
}

} // namespace

ReceiveDisplay::ReceiveDisplay(QWidget *parent) : QWidget(parent)
{
    m_timer.setInterval(33);
    connect(&m_timer, &QTimer::timeout, this, qOverload<>(&QWidget::update));
}

QSize ReceiveDisplay::sizeHint() const
{
    return {Theme::kDisplayWidth - 24, Theme::kSpi ? 134 : 212};
}

bool ReceiveDisplay::receiving() const
{
    return m_state == State::Monitoring || m_state == State::Recording;
}

void ReceiveDisplay::setState(State state, const StreamParams &params)
{
    m_params = params;
    if (state != m_state) {
        m_state = state;
        m_level = 0;
        m_saved.invalidate();
        m_elapsed.start();
        updateAnimation();
    }
    update();
}

void ReceiveDisplay::suspendMeter()
{
    setState(State::Active, m_params);
}

void ReceiveDisplay::setSpectrum(const QVector<float> &row)
{
    if (!m_timer.isActive() || row.isEmpty())
        return;
    const auto peak = *std::max_element(row.cbegin(), row.cend());
    m_level = qBound(0.f, Theme::normalizeDb(peak), 1.f);
}

void ReceiveDisplay::showSaved(double seconds)
{
    if (m_state != State::Recording)
        return;
    m_receipt = tr("Saved  ·  %1 s").arg(seconds, 0, 'f', 2);
    m_saved.start();
    update();
}

bool ReceiveDisplay::showingReceipt() const
{
    return m_saved.isValid() && !m_saved.hasExpired(kReceiptMs);
}

void ReceiveDisplay::updateAnimation()
{
    if (receiving() && isVisible())
        m_timer.start();
    else
        m_timer.stop();
}

void ReceiveDisplay::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    updateAnimation();
}

void ReceiveDisplay::hideEvent(QHideEvent *event)
{
    m_timer.stop();
    m_level = 0;
    QWidget::hideEvent(event);
}

void ReceiveDisplay::paintEvent(QPaintEvent *)
{
    const bool small = Theme::kSpi;
    const bool saved = showingReceipt();
    const int receiptAge = saved ? int(m_saved.elapsed()) : -1;
    const auto ink = receiving() ? Theme::rx : Theme::accent;
    QPainter p(this);
    p.fillRect(rect(), Theme::scope);
    p.setPen(Theme::faded(Theme::edge, 105));
    for (int x = 7; x < width(); x += 12)
        for (int y = 7; y < height(); y += 12)
            p.drawPoint(x, y);
    p.setPen(Theme::edge);
    p.drawRect(rect().adjusted(0, 0, -1, -1));
    p.fillRect(0, 0, 3, height(), ink);
    p.setRenderHint(QPainter::Antialiasing);
    const int left = width() * 39 / 100;
    const qreal phase = receiving() ? (m_elapsed.elapsed() % 1200) / 1200. : -1;
    drawReceiver(p, QRectF(5, 4, left - 11, height() - 8), ink, phase, m_level, receiptAge);

    QString title, detail;
    switch (m_state) {
    case State::NoReceiver:
        title = tr("NO RECEIVER");
        detail = tr("Tap RX to select a device");
        break;
    case State::Ready:
        title = tr("STANDBY");
        detail = tr("Ready to receive");
        break;
    case State::Monitoring:
        title = tr("MONITORING");
        detail = tr("Viewing only");
        break;
    case State::Recording:
        title = tr("AUTO CAPTURE");
        detail = saved ? m_receipt : tr("Listening for signals");
        break;
    case State::Active:
        title = tr("ACTIVE");
        detail = tr("Receiver running");
        break;
    }
    const int unit = small ? 11 : 17;
    const int mid = height() / 2;
    const int right = width() - (small ? 10 : 16);
    const auto line = [&](int x, int center, const QString &text, const QFont &font,
                          const QColor &color) {
        p.setFont(font);
        p.setPen(color);
        const int room = right - x;
        p.drawText(QRect(x, center - 2 * unit, room, 4 * unit),
                   Qt::AlignLeft | Qt::AlignVCenter,
                   p.fontMetrics().elidedText(text, Qt::ElideRight, room));
    };
    p.fillRect(left, mid - 4 * unit - 4, 8, 8, ink);
    line(left + 15, mid - 4 * unit, title, Theme::display(small ? 12 : 15), ink);
    const auto frequency = QString::number(m_params.frequencyHz / 1e6, 'f', 3);
    const auto digits = Theme::mono(small ? 23 : 35);
    const int suffix = left + QFontMetrics(digits).horizontalAdvance(frequency) + 6;
    line(left, mid - unit, frequency, digits, Theme::paper);
    line(suffix, mid - unit + unit / 3, tr("MHz"), Theme::display(small ? 12 : 16), ink);
    line(left, mid + unit, tr("%1 MS/s  ·  %2 dB")
         .arg(m_params.sampleRateHz / 1e6, 0, 'f', 3).arg(m_params.gainDb, 0, 'f', 1),
         Theme::mono(small ? 11 : 14), Theme::muted);
    p.fillRect(left, mid + 2 * unit, right - left, 1, Theme::edge);
    line(left, mid + 4 * unit, detail, Theme::display(small ? 12 : 15),
         saved ? Theme::rx : Theme::paper);
}

} // namespace duality
