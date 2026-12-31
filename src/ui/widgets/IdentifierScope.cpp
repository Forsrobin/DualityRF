#include "ui/widgets/IdentifierScope.h"
#include "ui/Theme.h"
#include "ui/components/Artwork.h"

#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <cmath>
#include <numbers>

namespace duality {
namespace {

using Theme::px;
constexpr double kStart = -150.;
constexpr double kSpan = 300.;
constexpr double kInner = .54;
constexpr double kOuter = .91;
constexpr int kLockMs = 480;
constexpr int kStaleMs = 600;
constexpr float kHighlightDb = 6.f;
const QColor kPeak("#ffcf72");

QPointF direction(double fraction)
{
    const double radians = (kStart + kSpan * fraction) * std::numbers::pi / 180.;
    return {std::sin(radians), -std::cos(radians)};
}

QRectF circle(QPointF origin, double r)
{
    return {origin.x() - r, origin.y() - r, 2 * r, 2 * r};
}

double magnitude(double dB)
{
    return std::clamp((dB + 120.) / 140., 0., 1.);
}

QString mhz(double hz)
{
    return QString::number(hz / 1e6, 'f', 3);
}

void text(QPainter &p, const QRectF &rect, const QString &value, QFont font,
          const QColor &colour, Qt::Alignment align = Qt::AlignCenter)
{
    while (font.pixelSize() > px(9) && QFontMetricsF(font).horizontalAdvance(value) > rect.width())
        font.setPixelSize(font.pixelSize() - 1);
    p.setFont(font);
    p.setPen(colour);
    p.drawText(rect, align, value);
}

} // namespace

IdentifierScope::IdentifierScope(QWidget *parent) : QWidget(parent)
{
    setObjectName("identifierScope");
    setAttribute(Qt::WA_OpaquePaintEvent);
    m_timer.setInterval(33);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        if (m_state == State::Locked && m_clock.elapsed() - m_lockMs >= kLockMs)
            m_timer.stop();
        update();
    });
}

void IdentifierScope::setTuning(const StreamParams &params, float threshold)
{
    m_params = params;
    m_threshold = threshold;
    m_grid = {};
    update();
}

double IdentifierScope::levelRadius(float db) const
{
    // Put the median about a tenth of the way up the trace. Expand the first
    // few dB above it, then roll off smoothly so strong peaks still fit.
    const double rise = std::max(0., db - m_floorDb + 2.5);
    return kInner + (kOuter - kInner) * (1. - std::exp(-rise / 26.));
}

void IdentifierScope::syncTimer()
{
    if (isVisible() && (m_state == State::Searching || m_state == State::Collecting ||
        (m_state == State::Locked && m_clock.elapsed() - m_lockMs < kLockMs))) {
        if (!m_timer.isActive())
            m_timer.start();
    } else {
        m_timer.stop();
    }
}

void IdentifierScope::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    syncTimer();
}

void IdentifierScope::hideEvent(QHideEvent *event)
{
    m_timer.stop();
    QWidget::hideEvent(event);
}

void IdentifierScope::setScan(const IdentifierScan &scan)
{
    const bool changed = m_state != scan.state();
    m_state = scan.state();
    if (changed) {
        m_grid = {};
        if (m_state == State::Searching || !m_clock.isValid())
            m_clock.start();
        if (m_state == State::Locked)
            m_lockMs = m_clock.elapsed();
        syncTimer();
    }
    const auto &row = scan.trace();
    if (row.isEmpty()) {
        m_frameMs = m_readoutMs = -1;
        m_peak.reset();
        m_levels.fill(-120.f);
        m_held.fill(-120.f);
        update();
        return;
    }

    const qint64 now = m_clock.elapsed();
    const auto dt = now - m_frameMs;
    const bool reseed = !m_peak || dt >= kStaleMs || m_state == State::Locked;
    const float fall = reseed ? 140.f : 0.12f * dt;
    m_frameMs = now;
    // Keep digits readable in a moving noise floor. Never delay a trigger or lock.
    if (changed || !m_peak || !scan.peak() || m_state != State::Searching ||
        now - m_readoutMs >= 140 || scan.peak()->powerDb > m_peak->powerDb) {
        m_peak = scan.peak();
        m_readoutMs = now;
    }

    // Peak pooling preserves narrow carriers. Only the displayed bars have
    // release smoothing. Detection and the saved envelope use every raw bin.
    std::array<float, kBars> bins;
    bins.fill(-120.f);
    m_held.fill(-120.f);
    for (qsizetype i = 0; i < row.size(); ++i) {
        const int bucket = i * kBars / row.size();
        bins[bucket] = std::max(bins[bucket], row[i]);
        if (m_state == State::Collecting)
            m_held[bucket] = std::max(m_held[bucket], scan.envelope()[i]);
    }
    for (int i = 0; i < kBars; ++i)
        m_levels[i] = std::max(bins[i], m_levels[i] - fall);

    // Estimate the background from the displayed bucket maxima. Sparse
    // carriers barely affect the median. Let it follow gain changes slowly,
    // hold it through burst gaps, then scale the final envelope once.
    if (reseed || m_state == State::Searching) {
        bins = m_levels;
        auto middle = bins.begin() + kBars / 2;
        std::nth_element(bins.begin(), middle, bins.end());
        const float blend = reseed ? 1.f : 1.f - std::exp(-dt / 400.f);
        m_floorDb += (*middle - m_floorDb) * blend;
    }

    // The timer coalesces FFT and sweep repaints. Draw state changes immediately.
    if (changed)
        update();
}

void IdentifierScope::drawGrid(QPainter &p, QPointF c, double r) const
{
    const bool idle = m_state == State::Idle;
    const auto ink = idle ? Theme::accent : Theme::rx;
    p.fillRect(rect(), Theme::scope);
    const int top = px(27);
    p.setPen(Theme::edge);
    p.drawRect(rect().adjusted(0, 0, -1, -1));
    p.drawLine(1, top, width() - 2, top);
    for (int x = px(10); x < width() - 1; x += px(10))
        for (int y = top + px(10); y < c.y() + r; y += px(10))
            p.fillRect(x, y, 1, 1, Theme::faded(Theme::muted, 36));

    p.setRenderHint(QPainter::Antialiasing);
    QRadialGradient glow(c, r);
    glow.setColorAt(.4, Theme::scope);
    glow.setColorAt(.57, Theme::faded(ink, 36));
    glow.setColorAt(1., Theme::faded(ink, 0));
    p.setPen(Qt::NoPen);
    p.setBrush(glow);
    p.drawEllipse(c, r, r);
    p.setBrush(Qt::NoBrush);
    const auto arc = [&](double scale) {
        p.drawArc(circle(c, scale * r), 240 * 16, -300 * 16);
    };
    p.setPen(QPen(Theme::faded(ink, 50), 1.));
    for (int step = 1; step < 5; ++step)
        arc(kInner + (kOuter - kInner) * step / 5.);
    p.setPen(QPen(Theme::faded(ink, 100), 1.));
    arc(kOuter);
    arc(kInner);

    // Divide the band into ten equal frequency intervals with minor graduations.
    for (int i = 0; i <= 100; ++i) {
        const QPointF v = direction(i / 100.) * r;
        const bool major = i % 10 == 0;
        if (major) {
            p.setPen(QPen(Theme::faded(ink, 60), 1.));
            p.drawLine(c + v * kInner, c + v * kOuter);
        }
        p.setPen(QPen(major ? ink : Theme::muted, major ? px(2) : 1));
        p.drawLine(c + .934 * v, c + v * (major ? 1.0 : i % 5 == 0 ? .98 : .955));
    }
    if (idle) {
        p.setPen(QPen(Theme::accent, px(1), Qt::DashLine));
        arc(kInner + magnitude(m_threshold) * (kOuter - kInner));
    }

    // The centre mark always points to the receiver tuning.
    p.setPen(Qt::NoPen);
    p.setBrush(Theme::accent);
    const auto north = c - QPointF(0, r);
    p.drawPolygon(QPolygonF{north + QPointF(-px(4), -2), north + QPointF(px(4), -2),
                            north + QPointF(0, px(6))});
    p.setBrush(Theme::scope);
    p.setPen(QPen(Theme::faded(ink, 130), 1));
    p.drawEllipse(c, r * .49, r * .49);
    p.setBrush(Qt::NoBrush);
    for (int i : {-1, 1}) {
        const double edge = m_params.frequencyHz + i * m_params.sampleRateHz * .5;
        const double x = c.x() + i * r * .57;
        text(p, {x - r * .42, c.y() + r * .88, r * .84, double(px(15))},
             mhz(edge), Theme::mono(px(11)), Theme::muted);
    }
    const int size = int(r * .31);
    p.drawPixmap(QPointF(c.x() - size / 2., c.y() + .74 * r - size / 2.),
                 Art::icon(Art::Glyph::Identifier, size, ink));
}

void IdentifierScope::drawSpectrum(QPainter &p, QPointF c, double r) const
{
    static const auto rays = [] {
        std::array<QPointF, kBars> rays;
        for (int i = 0; i < kBars; ++i)
            rays[i] = direction((i + .5) / kBars);
        return rays;
    }();

    const double width = kOuter - kInner;
    QRadialGradient ramp(c, r);
    ramp.setColorAt(kInner, QColor("#205055"));
    ramp.setColorAt(kInner + .12 * width, QColor("#357d78"));
    ramp.setColorAt(kInner + .36 * width, Theme::rx);
    ramp.setColorAt(kInner + .74 * width, QColor("#a0ffeb"));
    ramp.setColorAt(kOuter, Theme::paper);
    std::array<QLineF, kBars> bars;
    for (int i = 0; i < kBars; ++i) {
        const QPointF v = rays[i] * r;
        bars[i] = {c + kInner * v, c + levelRadius(m_levels[i]) * v};
    }
    p.setPen(QPen(QBrush(ramp), std::max(1.25, r * .010), Qt::SolidLine, Qt::FlatCap));
    p.drawLines(bars.data(), kBars);

    // Reproject the trigger with the bars. The numeric and linear meters
    // retain their fixed absolute dB scale.
    p.setPen(QPen(Theme::faded(Theme::accent, 190), px(1), Qt::DashLine));
    p.drawArc(circle(c, levelRadius(m_threshold) * r), 240 * 16, -300 * 16);
    if (m_state == State::Collecting) {
        p.setPen(QPen(Theme::paper, px(2)));
        for (int i = 0; i < kBars; ++i)
            if (m_held[i] > m_threshold)
                p.drawPoint(c + levelRadius(m_held[i]) * r * rays[i]);
    }

    const double offset = (m_peak->frequencyHz - m_params.frequencyHz) / m_params.sampleRateHz;
    const QPointF ray = direction(.5 + offset) * r;
    const auto point = c + levelRadius(m_peak->powerDb) * ray;
    // A noise-only maximum gets a quiet marker, never a full-height spoke.
    if (m_peak->powerDb - m_floorDb < kHighlightDb && m_state == State::Searching) {
        p.setPen(QPen(Theme::rx, px(3), Qt::SolidLine, Qt::RoundCap));
        p.drawPoint(point);
        return;
    }

    if (m_state != State::Searching) {
        // A short gold arc remains visible over the ticks during burst gaps
        // and after lock, even if the trigger is close to the background.
        const double angle = 90. - kSpan * offset;
        p.setPen(QPen(kPeak, px(2), Qt::SolidLine, Qt::RoundCap));
        p.drawArc(circle(c, 1.012 * r), qRound((angle - 5.) * 16), 10 * 16);
    }
    const auto base = c + kInner * ray;
    p.setPen(QPen(Theme::faded(kPeak, 70), px(6), Qt::SolidLine, Qt::RoundCap));
    p.drawLine(base, point);
    p.setPen(QPen(kPeak, px(2)));
    p.drawLine(base, point);
    p.setPen(Qt::NoPen);
    p.setBrush(Theme::faded(kPeak, 55));
    p.drawEllipse(point, px(9), px(9));
    p.setPen(QPen(Theme::scope, px(1)));
    p.setBrush(kPeak);
    p.drawEllipse(point, px(4), px(4));
    p.setBrush(Qt::NoBrush);
}

void IdentifierScope::drawDial(QPainter &p, QPointF c, double r, bool fresh) const
{
    const bool idle = m_state == State::Idle;
    const bool locked = m_state == State::Locked;
    const auto ink = idle ? Theme::accent : Theme::rx;
    const qint64 now = idle ? 0 : m_clock.elapsed();
    if (!idle && !locked) {
        const double phase = (now % 2400) / 2400.;
        const double angle = 90. - 360. * phase;
        QConicalGradient sweep(c, angle);
        sweep.setColorAt(0., Theme::faded(Theme::rx, 62));
        sweep.setColorAt(.19, Qt::transparent);
        sweep.setColorAt(1., Qt::transparent);
        QPainterPath annulus;
        annulus.addEllipse(circle(c, r * kOuter));
        annulus.addEllipse(circle(c, r * .495));
        p.fillPath(annulus, sweep);
        const auto v = direction((360. * phase + 150.) / kSpan) * r;
        p.setPen(QPen(Theme::faded(Theme::rx, 170), 1.));
        p.drawLine(c + .495 * v, c + kOuter * v);
    }

    if (fresh)
        drawSpectrum(p, c, r);

    if (locked) {
        const double ease = std::pow(1. - std::clamp((now - m_lockMs) / double(kLockMs), 0., 1.), 3.);
        p.setPen(QPen(ink, px(2)));
        for (int a : {0, 90, 180, 270})
            p.drawArc(circle(c, r * (.50 + .28 * ease)), (a - 11) * 16, 22 * 16);
    }
    const QString tag = idle ? tr("TUNED TO")
        : m_frameMs < 0 || (!locked && now - m_frameMs >= kStaleMs) ? tr("AWAITING RX")
        : !fresh ? tr("NO PEAK") : locked ? tr("CENTRE")
        : m_state == State::Collecting ? tr("BURST PEAK") : tr("LIVE PEAK");
    const auto label = [&](double y, double h, const QString &s, QFont font, QColor colour) {
        text(p, {c.x() - .455 * r, c.y() + r * (y - h / 2), .91 * r, h * r}, s, font, colour);
    };
    label(-.23, .19, tag, Theme::display(qRound(r * .10)), ink);
    label(0., .34, mhz(fresh ? m_peak->frequencyHz : m_params.frequencyHz),
          Theme::display(qRound(r * .25)), Theme::paper);
    label(.23, .19, tr("MHz"), Theme::mono(qRound(r * .12)), Theme::muted);
}

void IdentifierScope::drawReadings(QPainter &p, const QRectF &area, bool fresh) const
{
    const double w = area.width() / 3.;
    const double y = area.top();
    const auto value = [&](int column, const QString &name, const QString &reading, QColor ink) {
        const double left = column * w + px(2);
        text(p, {left, y + px(6), w - px(4), double(px(15))},
             name, Theme::display(px(10)), Theme::muted);
        text(p, {left, y + px(21), w - px(4), double(px(21))},
             reading, Theme::mono(px(14)), ink);
    };
    p.fillRect(area, Theme::panel);
    for (int i : {1, 2})
        p.fillRect(QRectF(w * i, y + px(8), 1, px(33)), Theme::edge);
    const auto dash = QStringLiteral("—");
    const bool triggered = fresh && m_state != State::Searching;
    value(0, tr("PEAK"), fresh ? tr("%1 dB").arg(m_peak->powerDb, 0, 'f', 1) : dash,
          triggered ? kPeak : Theme::rx);
    value(1, tr("TRIGGER"), tr("%1 dB").arg(m_threshold), Theme::accent);
    const double offset = fresh ? std::round((m_peak->frequencyHz - m_params.frequencyHz) / 100.) / 10. : 0.;
    const auto sign = offset > 0. ? QStringLiteral("+") : QString();
    value(2, tr("OFFSET"), fresh ? sign + tr("%1 kHz").arg(offset, 0, 'f', 1) : dash, Theme::paper);

    const double stride = (area.width() - 2 * px(8)) / 56.;
    for (int i = 0; i < 56; ++i) {
        const QRectF bar(px(8) + i * stride, y + px(50), stride - px(1), px(7));
        const auto lit = (i + .5) / 56.;
        p.fillRect(bar, !fresh || lit > magnitude(m_peak->powerDb) ? Theme::edge :
                   lit > magnitude(m_threshold) ? kPeak : Theme::rx);
    }
    const double trigger = px(8) + magnitude(m_threshold) * 56 * stride;
    p.fillRect(QRectF(trigger - 1, y + px(47), px(2), px(13)), Theme::accent);
}

void IdentifierScope::paintEvent(QPaintEvent *)
{
    const bool idle = m_state == State::Idle;
    const bool locked = m_state == State::Locked;
    const auto elapsed = idle ? 0 : locked ? m_lockMs : m_clock.elapsed();
    const bool fresh = m_peak && (locked || elapsed - m_frameMs < kStaleMs);
    const double top = px(27);
    const double bottom = height() - (idle ? 0 : px(67));
    const double radius = std::min(width() * .475, (bottom - top - px(23)) / 1.94);
    const QPointF c(width() * .5, (bottom + top - px(14)) * .5 + radius * .06);
    // Keep ticks, labels, grid and radial shading out of the 30 Hz paint path.
    if (m_grid.size() != size()) {
        m_grid = QPixmap(size());
        QPainter background(&m_grid);
        drawGrid(background, c, radius);
    }
    QPainter p(this);
    p.drawPixmap(0, 0, m_grid);
    p.setRenderHint(QPainter::Antialiasing);
    const auto ink = idle ? Theme::accent : Theme::rx;
    const auto status = idle ? tr("STANDBY") : locked ? tr("SIGNAL LOCKED")
        : m_state == State::Collecting ? tr("TRACKING") : tr("SEARCHING");
    p.fillRect(px(9), px(10), px(7), px(7), ink);
    text(p, {double(px(21)), 0., width() * .5, top}, status,
         Theme::display(px(12)), ink, Qt::AlignLeft | Qt::AlignVCenter);
    const auto rate = tr("%1 MS/s").arg(m_params.sampleRateHz / 1e6, 0, 'f', 1);
    const auto stamp = QStringLiteral("%1:%2").arg(elapsed / 60000, 2, 10, QLatin1Char('0'))
                                                .arg(elapsed / 1000 % 60, 2, 10, QLatin1Char('0'));
    text(p, {width() * .48, 0., width() * .52 - px(8), top},
         idle ? rate : rate + "  " + stamp, Theme::mono(px(11)), Theme::muted,
         Qt::AlignRight | Qt::AlignVCenter);
    drawDial(p, c, radius, fresh);
    if (!idle)
        drawReadings(p, {0., bottom, double(width()), height() - bottom}, fresh);
}

} // namespace duality
