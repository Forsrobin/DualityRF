#include "ui/panels/SessionList.h"

#include "storage/Session.h"
#include "ui/Theme.h"
#include "ui/components/Artwork.h"

#include <QLabel>
#include <QListWidget>
#include <QScroller>
#include <QVBoxLayout>

namespace duality {

SessionList::SessionList(SessionStore *store, QWidget *parent)
    : QWidget(parent), m_store(store), m_list(new QListWidget(this)),
      m_empty(new QWidget(this))
{
    m_list->setSelectionMode(QAbstractItemView::NoSelection);
    m_list->setCursor(Qt::PointingHandCursor);
    m_list->setAlternatingRowColors(true);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    QScroller::grabGesture(m_list->viewport(), QScroller::TouchGesture);

    auto *empty = new QVBoxLayout(m_empty);
    auto *icon = new QLabel(m_empty);
    icon->setPixmap(Art::icon(Art::Glyph::Sessions, 44, Theme::accent));
    auto *title = new QLabel(tr("No sessions yet"), m_empty);
    auto *hint = new QLabel(tr("New recordings will appear here."), m_empty);
    Theme::setRole(title, "title");
    Theme::setRole(hint, "muted");
    empty->addStretch();
    for (auto *label : {icon, title, hint})
        empty->addWidget(label, 0, Qt::AlignHCenter);
    empty->addStretch();

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_list);
    layout->addWidget(m_empty);
    connect(m_list, &QListWidget::itemClicked, this, [this](QListWidgetItem *item) {
        emit sessionActivated(item->data(Qt::UserRole).toString());
    });
}

void SessionList::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    refresh();
}

void SessionList::refresh()
{
    // Hidden lists refresh on reveal instead of reading every metadata file
    // three times at startup and after every recorded segment.
    if (!isVisible())
        return;
    m_list->clear();
    const auto dirs = m_store->listSessionDirs();
    for (const QString &dir : dirs) {
        auto session = Session::load(dir);
        if (!session)
            continue;
        const int count = session->recordings().size();
        const auto created = session->created().toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm"));
        const bool newest = m_list->count() == 0;
        const QString details = count == 1 ? tr("1 recording") : tr("%1 recordings").arg(count);
        auto *item = new QListWidgetItem(
            session->name() + "\n" + details + "   ·   " + created + (newest ? tr("   ·   Latest") : QString()),
            m_list);
        item->setData(Qt::UserRole, dir);
        item->setSizeHint(QSize(0, m_list->fontMetrics().height() * 2 + 18));
        if (newest)
            item->setForeground(Theme::rx);
    }
    m_empty->setVisible(!m_list->count());
    m_list->setVisible(m_list->count() > 0);
    emit sessionsAvailable(m_list->count() > 0);
}

} // namespace duality
