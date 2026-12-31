#include "ui/SettingsPage.h"

#include "core/Version.h"
#include "ui/Theme.h"
#include "ui/components/Artwork.h"

#include <QAbstractButton>
#include <QLabel>
#include <QPainter>
#include <QVBoxLayout>

namespace duality {
namespace {

class MenuRow final : public QAbstractButton {
public:
    MenuRow(Art::Glyph glyph, const QString &name, const QString &hint, QWidget *parent)
        : QAbstractButton(parent), m_hint(hint), m_icon(Art::icon(glyph, Theme::px(26), Theme::accent))
    {
        setText(name);
        setAccessibleDescription(hint);
        setCursor(Qt::PointingHandCursor);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    QSize sizeHint() const override { return {Theme::px(280), Theme::px(76)}; }

    void paintEvent(QPaintEvent *) override
    {
        using Theme::px;
        QPainter p(this);
        p.fillRect(rect(), isDown() ? Theme::pressed : Theme::panel);
        p.setPen(hasFocus() && testAttribute(Qt::WA_KeyboardFocusChange)
                     ? Theme::accent : Theme::edge);
        p.drawRect(rect().adjusted(0, 0, -1, -1));
        const int cy = height() / 2;
        p.drawPixmap(px(13), cy - m_icon.height() / 2, m_icon);
        const int left = px(52);
        const int room = width() - left - px(27);
        p.setPen(Theme::paper);
        p.setFont(Theme::display(px(16)));
        p.drawText(left, cy - px(22), room, px(24), Qt::AlignVCenter, text());
        p.setFont(Theme::mono(px(11)));
        p.setPen(Theme::muted);
        p.drawText(left, cy + px(3), room, px(19), Qt::AlignVCenter,
                   p.fontMetrics().elidedText(m_hint, Qt::ElideRight, room));

        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(Theme::accent, px(2), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        const int x = width() - px(13);
        p.drawPolyline(QPolygon{{x - px(5), cy - px(5)}, {x, cy}, {x - px(5), cy + px(5)}});
    }

private:
    QString m_hint;
    QPixmap m_icon;
};

} // namespace

SettingsPage::SettingsPage(QWidget *parent) : QWidget(parent)
{
    auto *menu = new QVBoxLayout(this);
    const int gap = Theme::px(8);
    menu->setContentsMargins(gap, gap, gap, gap);
    menu->setSpacing(gap);
    const auto section = [this, menu](const QString &name) {
        auto *label = new QLabel(name, this);
        Theme::setRole(label, "section");
        menu->addWidget(label);
    };
    const auto entry = [this, menu](Art::Glyph glyph, const QString &name,
                                    const QString &hint, auto action) {
        auto *button = new MenuRow(glyph, name, hint, this);
        connect(button, &QAbstractButton::clicked, this, action);
        menu->addWidget(button);
    };

    section(tr("RECORDINGS"));
    entry(Art::Glyph::Sessions, tr("SESSIONS"), tr("Browse and play recordings"),
          &SettingsPage::sessionsRequested);
    entry(Art::Glyph::Debug, tr("DEBUG"), tr("Compare signals and spectra"),
          &SettingsPage::debugRequested);
    menu->addSpacing(gap);
    section(tr("SYSTEM"));
    entry(Art::Glyph::About, tr("ABOUT"), tr("Duality RF  /  v%1").arg(QLatin1String(kVersion)),
          &SettingsPage::aboutRequested);
    menu->addStretch();
}

} // namespace duality
