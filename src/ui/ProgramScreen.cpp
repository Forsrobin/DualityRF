#include "ui/ProgramScreen.h"

#include "ui/Theme.h"
#include "ui/components/Artwork.h"
#include "ui/components/DeviceBadge.h"
#include "ui/components/ProgramInfo.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QToolButton>
#include <QVBoxLayout>

namespace duality {

ProgramScreen::ProgramScreen(const QString &title, QWidget *content, QWidget *parent)
    : QWidget(parent), m_title(title)
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *bar = new QWidget(this);
    bar->setObjectName(QStringLiteral("programBar"));
    bar->setFixedHeight(Theme::kBarHeight);
    auto *row = new QHBoxLayout(bar);
    row->setContentsMargins(4, 2, 4, 4);
    row->setSpacing(4);

    auto *back = new QToolButton(bar);
    back->setObjectName(QStringLiteral("backButton"));
    back->setIcon(Art::icon(Art::Glyph::Back, Theme::px(21), Theme::base));
    back->setIconSize(QSize(Theme::px(21), Theme::px(21)));
    back->setCursor(Qt::PointingHandCursor);
    back->setAccessibleName(tr("Back"));
    back->setFixedSize(Theme::kSpi ? 38 : 48, Theme::kSpi ? 32 : Theme::kControlHeight);
    connect(back, &QToolButton::clicked, this, &ProgramScreen::backRequested);
    row->addWidget(back);

    auto *label = new QLabel(title, bar);
    label->setObjectName(QStringLiteral("programTitle"));
    label->setContentsMargins(3, 0, 0, 0);
    row->addWidget(label);
    m_info = new ProgramInfo(bar);
    row->addWidget(m_info);
    row->addStretch(1);
    m_rxBadge = new DeviceBadge(DeviceBadge::Direction::Rx, bar);
    m_txBadge = new DeviceBadge(DeviceBadge::Direction::Tx, bar);
    connect(m_txBadge, &DeviceBadge::clicked, this, &ProgramScreen::txClicked);
    connect(m_rxBadge, &DeviceBadge::clicked, this, &ProgramScreen::rxClicked);
    row->addWidget(m_rxBadge);
    row->addWidget(m_txBadge);
    root->addWidget(bar);
    root->addWidget(content, 1);
}

void ProgramScreen::setTxName(const QString &name) { m_txBadge->setDeviceName(name); }
void ProgramScreen::setRxName(const QString &name) { m_rxBadge->setDeviceName(name); }

void ProgramScreen::setInfo(const QString &title, const QString &body)
{
    m_info->setInfo(title.isEmpty() ? m_title : title, body);
}

} // namespace duality
