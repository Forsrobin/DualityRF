#include "ui/HomePage.h"

#include "core/Version.h"
#include "ui/Theme.h"
#include "ui/components/DeviceBadge.h"
#include "ui/panels/ProgramLayout.h"

#include <QGridLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QTime>
#include <QTimer>
#include <QVariantAnimation>

namespace duality {

namespace {
class ProgramKey : public QAbstractButton {
public:
    ProgramKey(const QString &title, Art::Glyph glyph, int number, QWidget *parent)
        : QAbstractButton(parent), m_serial(QStringLiteral("%1").arg(number, 2, 10, QLatin1Char('0'))),
          m_mark(Art::icon(glyph, Theme::px(32), Theme::accent)), m_pressed(Art::icon(glyph, Theme::px(32), Theme::base))
    {
        setText(title);
        setObjectName(QStringLiteral("programKey"));
        setCursor(Qt::PointingHandCursor);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        m_lift.setDuration(145);
        m_lift.setStartValue(1.);
        m_lift.setEndValue(0.);
        m_lift.setEasingCurve(QEasingCurve::OutCubic);
        connect(&m_lift, &QVariantAnimation::valueChanged, this, [this] { update(); });
        connect(this, &QAbstractButton::released, &m_lift, [this] { m_lift.start(); });
    }

    QSize sizeHint() const override { return {Theme::px(92), Theme::px(64)}; }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        const int w = width() - 1, h = height() - 1;
        const QPolygon plate{{0, 0}, {w - 8, 0}, {w, 8}, {w, h}, {0, h}};
        QLinearGradient metal(0, 0, 0, h);
        metal.setColorAt(0, QColor("#333340"));
        metal.setColorAt(1, QColor("#1c1c25"));
        p.setPen(isDown() ? Theme::accent : Theme::edge);
        p.setBrush(isDown() ? QBrush(Theme::accent) : QBrush(metal));
        p.drawPolygon(plate);
        if (!isDown()) {
            p.setPen(QColor("#636174"));
            p.drawLine(1, 0, w - 9, 0);
            p.setPen(QColor("#111117"));
            p.drawLine(1, h - 1, w - 1, h - 1);
        }
        p.setFont(Theme::mono(Theme::px(10)));
        p.setPen(isDown() ? Theme::base : QColor("#aaa7bb"));
        p.drawText(Theme::px(6), Theme::px(14), m_serial);
        const auto lift = m_lift.state() == QAbstractAnimation::Running ? m_lift.currentValue().toReal() : 0.;
        p.translate(0, isDown() ? 2 : qRound(2 * lift));
        p.drawPixmap((width() - m_mark.width()) / 2, (height() - Theme::px(53)) / 2, isDown() ? m_pressed : m_mark);
        p.setFont(Theme::display(Theme::px(14)));
        p.setPen(isDown() ? Theme::base : Theme::paper);
        p.drawText(QRect(0, height() / 2 + Theme::px(8), width(), Theme::px(21)), Qt::AlignCenter, text());
        if (hasFocus() && testAttribute(Qt::WA_KeyboardFocusChange))
            p.fillRect(0, h - 2, width(), 3, Theme::accent);
    }

private:
    QString m_serial;
    QPixmap m_mark, m_pressed;
    QVariantAnimation m_lift;
};
} // namespace

HomePage::HomePage(QWidget *parent)
    : QWidget(parent), m_grid(new QGridLayout), m_clock(new QLabel(this)),
      m_tick(new QTimer(this)),
      m_txBadge(new DeviceBadge(DeviceBadge::Direction::Tx, this)),
      m_rxBadge(new DeviceBadge(DeviceBadge::Direction::Rx, this))
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    auto *header = new QLabel(this);
    header->setAccessibleName(QStringLiteral("Duality RF"));
    header->setPixmap(Art::banner());
    header->setFixedHeight(Theme::px(82));
    root->addWidget(header);

    auto *devices = new QHBoxLayout;
    devices->setSpacing(2);
    devices->addWidget(m_rxBadge, 1);
    devices->addWidget(m_txBadge, 1);
    root->addLayout(devices);
    connect(m_txBadge, &DeviceBadge::clicked, this, &HomePage::txClicked);
    connect(m_rxBadge, &DeviceBadge::clicked, this, &HomePage::rxClicked);

    const int margin = Theme::px(7);
    m_grid->setContentsMargins(margin, margin, margin, margin);
    m_grid->setSpacing(Theme::px(5));
    auto *keys = new QWidget;
    keys->setLayout(m_grid);
    auto *scroll = ProgramLayout::scroll(keys);
    scroll->setObjectName("launcherScroll");
    root->addWidget(scroll, 1);

    auto *footer = new QHBoxLayout;
    footer->setContentsMargins(10, 0, 7, 6);
    footer->setSpacing(7);
    auto *dial = new QLabel(this);
    dial->setPixmap(Art::icon(Art::Glyph::Clock, Theme::px(16), Theme::accent));
    footer->addWidget(dial);
    m_clock->setObjectName(QStringLiteral("clockReadout"));
    footer->addWidget(m_clock);
    footer->addStretch();
    auto *version = new QLabel(QStringLiteral("v%1").arg(QLatin1String(kVersion)), this);
    version->setObjectName(QStringLiteral("versionLabel"));
    Theme::setRole(version, "muted");
    footer->addWidget(version);
    footer->addStretch();
    auto *exit = new QPushButton(Art::icon(Art::Glyph::Power, Theme::px(16), Theme::tx), tr("EXIT"), this);
    exit->setObjectName(QStringLiteral("exitButton"));
    exit->setCursor(Qt::PointingHandCursor);
    exit->setIconSize(QSize(Theme::px(16), Theme::px(16)));
    exit->setFixedSize(Theme::px(75), Theme::px(32));
    connect(exit, &QPushButton::clicked, this, &HomePage::exitRequested);
    footer->addWidget(exit);
    root->addLayout(footer);

    connect(m_tick, &QTimer::timeout, this, &HomePage::updateClock);
}

QAbstractButton *HomePage::addProgram(const QString &name, Art::Glyph glyph)
{
    const int index = m_grid->count();
    auto *tile = new ProgramKey(name, glyph, index + 1, this);
    // Keep key size independent of the number of registered programs.
    tile->setFixedHeight(Theme::kSpi ? 68 : 124);
    m_grid->addWidget(tile, index / 3, index % 3);
    return tile;
}

void HomePage::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    updateClock();
    m_tick->start(1000);
}

void HomePage::hideEvent(QHideEvent *event)
{
    m_tick->stop();
    QWidget::hideEvent(event);
}

void HomePage::updateClock()
{
    m_clock->setText(QTime::currentTime().toString(QStringLiteral("HH:mm:ss")));
}

void HomePage::setTxName(const QString &name) { m_txBadge->setDeviceName(name); }
void HomePage::setRxName(const QString &name) { m_rxBadge->setDeviceName(name); }

} // namespace duality
