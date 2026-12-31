#include "ui/SplashPage.h"

#include "core/Version.h"
#include "ui/Theme.h"
#include "ui/components/Artwork.h"

#include <QPainter>

#include <algorithm>

namespace duality {

SplashPage::SplashPage(QWidget *parent)
    : QWidget(parent), m_scene(Art::landscape(true)), m_wordmark(Theme::artPx(260), Theme::artPx(45))
{
    m_wordmark.fill(Qt::transparent);
    QPainter painter(&m_wordmark);
    Art::wordmark(painter, m_wordmark.rect(), Theme::accent);
    m_boot.setDuration(1900);
    m_boot.setStartValue(0.);
    m_boot.setEndValue(1.);
    connect(&m_boot, &QVariantAnimation::valueChanged, this, [this] { update(); });
    connect(&m_boot, &QVariantAnimation::finished, this, &SplashPage::finished);
}

void SplashPage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    m_boot.start();
}

void SplashPage::hideEvent(QHideEvent *event)
{
    m_boot.stop();
    QWidget::hideEvent(event);
}

void SplashPage::paintEvent(QPaintEvent *)
{
    const double t = m_boot.currentValue().toReal();
    const double reveal = QEasingCurve(QEasingCurve::OutCubic).valueForProgress(qMin(1., t * 3));
    QPainter p(this);
    p.fillRect(rect(), Theme::base);
    p.save();
    p.setOpacity(reveal);
    const int slide = qRound((1 - reveal) * Theme::artPx(44));
    p.drawPixmap(0, slide, m_scene);
    p.translate(0, slide);
    p.scale(width() / 320., width() / 320.);
    p.setRenderHint(QPainter::Antialiasing);
    // Expanding radio waves from the mast tip, with no synthetic signal data.
    for (int i = 0; i < 4; ++i) {
        const double phase = t * 1.65 - i * .29;
        if (phase <= 0 || phase > 1)
            continue;
        const double radius = 6 + 145 * phase;
        p.setOpacity((1 - phase) * reveal);
        p.setPen(QPen(Theme::paper, 3.5 - 2 * phase));
        const QRectF ring(160 - radius, 66 - radius, radius * 2, radius * 2);
        for (int angle : {-35, 145})
            p.drawArc(ring, angle * 16, 70 * 16);
    }
    p.restore();

    const double type = qBound(0., (t - .1) * 4, 1.);
    p.save();
    p.setOpacity(type);
    const int titleY = m_scene.height() + (Theme::kSpi ? 2 : 32);
    p.translate(0, (1 - type) * Theme::artPx(12));
    p.drawPixmap(Theme::artPx(30), titleY, m_wordmark);
    QFont label = Theme::display(Theme::artPx(13));
    label.setLetterSpacing(QFont::AbsoluteSpacing, Theme::artPx(3));
    p.setFont(label);
    p.setPen(Theme::paper);
    p.drawText(QRect(0, titleY + Theme::artPx(55), width(), Theme::artPx(23)), Qt::AlignCenter, tr("SDR TERMINAL"));
    p.restore();

    // Animation timeline only. Device discovery finishes independently.
    const double progress = std::min(1., t / .92);
    p.setPen(Theme::muted);
    p.translate(0, height() - Theme::artPx(480));
    p.scale(width() / 320., width() / 320.);
    p.setFont(Theme::mono(11));
    p.drawText(30, 425, progress < 1 ? tr("INITIALIZING") : tr("OPENING CONSOLE"));
    p.drawText(QRect(160, 410, 130, 20), Qt::AlignRight | Qt::AlignVCenter,
               QStringLiteral("v%1").arg(QLatin1String(kVersion)));
    for (int i = 0; i < 26; ++i)
        p.fillRect(30 + 10 * i, 435, 8, 8, i < 26 * progress ? Theme::accent : Theme::edge);
}

} // namespace duality
