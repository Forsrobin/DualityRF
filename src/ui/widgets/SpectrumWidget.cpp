#include "ui/widgets/SpectrumWidget.h"

#include "ui/Theme.h"

#include <QGestureEvent>
#include <QMouseEvent>
#include <QPinchGesture>
#include <QPainter>
#include <QPainterPath>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace duality {

namespace {
const int kScaleHeight = Theme::px(18);

QString formatHz(double hz)
{
    if (std::abs(hz) >= 1e9)
        return QStringLiteral("%1 GHz").arg(hz / 1e9, 0, 'f', 3);
    if (std::abs(hz) >= 1e6)
        return QStringLiteral("%1 MHz").arg(hz / 1e6, 0, 'f', 3);
    if (std::abs(hz) >= 1e3)
        return QStringLiteral("%1 kHz").arg(hz / 1e3, 0, 'f', 1);
    return QStringLiteral("%1 Hz").arg(hz, 0, 'f', 0);
}

} // namespace

SpectrumWidget::SpectrumWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(120);
    if (!Theme::kSpi)
        grabGesture(Qt::PinchGesture);
    setAttribute(Qt::WA_OpaquePaintEvent);
}

void SpectrumWidget::setAxis(double centerHz, double spanHz)
{
    m_centerHz = centerHz;
    m_spanHz = spanHz;
    update();
}

void SpectrumWidget::setTrace(const QVector<float> &db)
{
    m_trace = db;
    if (m_peakHold) {
        if (m_peaks.size() != db.size())
            m_peaks = db;
        else
            for (int i = 0; i < db.size(); ++i)
                m_peaks[i] = std::max(m_peaks[i], db[i]);
    }
    update();
}

void SpectrumWidget::setSecondaryTrace(const QVector<float> &db)
{
    m_secondary = db;
    update();
}

void SpectrumWidget::setPeakHold(bool enabled)
{
    m_peakHold = enabled;
    m_peaks.clear();
    update();
}

void SpectrumWidget::setMarkers(const QVector<SpectrumMarker> &markers)
{
    m_markers = markers;
    update();
}

void SpectrumWidget::setCaptureRange(double centerHz, double widthHz)
{
    m_rangeCenterHz = centerHz;
    m_rangeWidthHz = widthHz;
    update();
}

void SpectrumWidget::clear()
{
    m_trace.clear();
    m_secondary.clear();
    m_peaks.clear();
    m_markers.clear();
    update();
}

void SpectrumWidget::clampView()
{
    m_zoom = std::clamp(m_zoom, 1.0, 64.0);
    const double half = 0.5 / m_zoom;
    m_viewCenter = std::clamp(m_viewCenter, half, 1.0 - half);
}

int SpectrumWidget::frequencyToX(double hz) const
{
    if (m_spanHz <= 0.0)
        return -1;
    const double frac = 0.5 + (hz - m_centerHz) / m_spanHz;
    const double x = (frac - visibleStart()) / visibleWidth() * (width() - 1);
    return static_cast<int>(std::lround(x));
}

void SpectrumWidget::drawCaptureRange(QPainter &painter) const
{
    if (m_rangeWidthHz <= 0.0 || m_spanHz <= 0.0)
        return;
    const int w = width();
    const int h = height() - kScaleHeight;
    const int lo = frequencyToX(m_rangeCenterHz - m_rangeWidthHz / 2.0);
    const int hi = frequencyToX(m_rangeCenterHz + m_rangeWidthHz / 2.0);
    if (hi < 0 || lo >= w)
        return;

    painter.fillRect(QRect(QPoint(std::max(lo, 0), 0),
                           QPoint(std::min(hi, w - 1), h - 1)),
                     Theme::faded(Theme::accent, 30));
    painter.setPen(QPen(Theme::accent, 1.0, Qt::DashLine));
    if (lo >= 0)
        painter.drawLine(lo, 0, lo, h - 1);
    if (hi < w)
        painter.drawLine(hi, 0, hi, h - 1);
}

void SpectrumWidget::drawMarkers(QPainter &painter) const
{
    if (m_markers.isEmpty() || m_spanHz <= 0.0)
        return;
    const int w = width();
    const int h = height() - kScaleHeight;
    const QColor color = Theme::paper;
    QRegion occupied;
    const int fontH = painter.fontMetrics().height();

    for (const SpectrumMarker &m : m_markers) {
        const int x = frequencyToX(m.frequencyHz);
        if (x < 0 || x >= w)
            continue;
        painter.setPen(QPen(color, 1.0));
        painter.drawLine(x, fontH + 4, x, h - 1);
        const QString label = formatHz(m.frequencyHz);
        const int tw = painter.fontMetrics().horizontalAdvance(label);
        if (tw + 6 > w)
            continue;
        const QRect tag(std::clamp(x - tw / 2, 3, w - tw - 3) - 3, 0, tw + 6, fontH + 2);
        if (!occupied.intersects(tag)) {
            occupied += tag;
            painter.fillRect(tag, color);
            painter.setPen(Theme::base);
            painter.drawText(tag, Qt::AlignCenter, label);
        }
    }
}

void SpectrumWidget::drawTrace(QPainter &painter, const QVector<float> &db,
                               const QColor &color) const
{
    if (db.isEmpty())
        return;
    const int w = width();
    const int h = height() - kScaleHeight;
    const double start = visibleStart();
    const double vw = visibleWidth();

    QPainterPath path;
    for (int x = 0; x < w; ++x) {
        const int n = db.size();
        const int from = qBound(0, int((start + vw * x / w) * n), n - 1);
        const int end = qBound(from + 1, int((start + vw * (x + 1) / w) * n), n);
        const auto peak = *std::max_element(db.cbegin() + from, db.cbegin() + end);
        const float t = Theme::normalizeDb(peak);
        const double y = h - 1 - std::clamp(t, 0.0f, 1.0f) * (h - 1);
        if (x == 0)
            path.moveTo(x, y);
        else
            path.lineTo(x, y);
    }
    if (color == Theme::rx) {
        QPainterPath area = path;
        area.lineTo(w - 1, h);
        area.lineTo(0, h);
        QLinearGradient fill(0, 0, 0, h);
        fill.setColorAt(0, Theme::faded(Theme::rx, 120));
        fill.setColorAt(1, Theme::faded(Theme::rx, 12));
        painter.fillPath(area, fill);
    }
    painter.setPen(QPen(color, 1.25));
    painter.drawPath(path);
}

void SpectrumWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), Theme::scope);
    const int w = width(), h = height() - kScaleHeight;
    if (w < 2 || h < 2)
        return;

    p.setFont(Theme::mono(Theme::px(10)));
    p.setPen(QColor("#2b2b3c"));
    const float range = Theme::kMaxDb - Theme::kMinDb;
    for (int db = 0; db < range; db += 10) {
        const int y = qRound(db / range * (h - 1));
        p.drawLine(0, y, w, y);
    }
    for (int i = 1; i < 8; ++i)
        p.drawLine(w * i / 8, 0, w * i / 8, h);
    p.setPen(QPen(Theme::edge, 1, Qt::DashLine));
    p.drawLine(w / 2, 0, w / 2, h);
    drawCaptureRange(p);
    drawTrace(p, m_trace, Theme::rx);
    drawTrace(p, m_secondary, Theme::accent);
    if (m_peakHold)
        drawTrace(p, m_peaks, Theme::tx);

    p.setPen(Theme::muted);
    const int step = h < Theme::px(100) ? 40 : 20;
    for (int db = 0; db < range; db += step) {
        const int y = qRound(db / range * (h - 1));
        if (y + Theme::px(11) < h)
            p.drawText(5, y + Theme::px(10), QStringLiteral("%1 dB").arg(-db));
    }
    drawMarkers(p);

    // Independent readout strip. Three real tick positions leave enough
    // space for the units even on the short, stacked plot screens.
    p.fillRect(0, h, w, kScaleHeight, Theme::panel);
    if (m_spanHz > 0) {
        for (int i = 0; i < 3; ++i) {
            const double frac = visibleStart() + visibleWidth() * i / 2;
            const auto label = formatHz(m_centerHz + (frac - .5) * m_spanHz);
            p.setPen(i == 1 ? Theme::accent : Theme::muted);
            const auto align = i == 0 ? Qt::AlignLeft : i == 1 ? Qt::AlignHCenter : Qt::AlignRight;
            p.drawText(QRect(5, h, w - 10, kScaleHeight), Qt::AlignVCenter | align, label);
        }
    }
}

void SpectrumWidget::zoomAt(double factor, double previousX, double currentX)
{
    // Keep the frequency under the fingers stable as the pinch centre moves.
    const double pixels = std::max(1, width() - 1);
    const double anchor = visibleStart() + visibleWidth() * previousX / pixels;
    m_zoom = std::clamp(m_zoom * factor, 1.0, 64.0);
    m_viewCenter = anchor - (currentX / pixels - .5) * visibleWidth();
    clampView();
    update();
}

bool SpectrumWidget::event(QEvent *event)
{
    if (event->type() == QEvent::Gesture) {
        auto *gestures = static_cast<QGestureEvent *>(event);
        auto *pinch = static_cast<QPinchGesture *>(gestures->gesture(Qt::PinchGesture));
        if (pinch) {
            m_dragX = -1;
            if (pinch->state() == Qt::GestureUpdated)
                zoomAt(pinch->scaleFactor(), mapFromGlobal(pinch->lastCenterPoint()).x(),
                       mapFromGlobal(pinch->centerPoint()).x());
            gestures->accept(pinch);
            return true;
        }
    }
    return QWidget::event(event);
}

void SpectrumWidget::wheelEvent(QWheelEvent *event)
{
    const double x = event->position().x();
    zoomAt(event->angleDelta().y() > 0 ? 1.25 : 0.8, x, x);
}

void SpectrumWidget::mousePressEvent(QMouseEvent *event)
{
    m_dragX = event->pos().x();
}

void SpectrumWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_dragX < 0)
        return;
    const int dx = event->pos().x() - m_dragX;
    m_dragX = event->pos().x();
    m_viewCenter -= visibleWidth() * dx / std::max(1, width() - 1);
    clampView();
    update();
}

void SpectrumWidget::mouseDoubleClickEvent(QMouseEvent *)
{
    m_zoom = 1.0;
    m_viewCenter = 0.5;
    m_peaks.clear();
    update();
}

} // namespace duality
