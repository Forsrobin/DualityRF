#include "ui/panels/SessionList.h"

#include "storage/Session.h"
#include "ui/Theme.h"
#include "ui/components/Artwork.h"

#include <QLabel>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QListWidget>
#include <QScroller>
#include <QVBoxLayout>

namespace duality {

namespace {
constexpr int kTitle = Qt::UserRole + 1;
constexpr int kDate = Qt::UserRole + 2;
constexpr int kCount = Qt::UserRole + 3;

class SessionDelegate final : public QStyledItemDelegate {
public:
    explicit SessionDelegate(QObject *parent)
        : QStyledItemDelegate(parent),
          m_folder(Art::icon(Art::Glyph::Sessions, Theme::px(23), Theme::accent)),
          m_latest(Art::icon(Art::Glyph::Sessions, Theme::px(23), Theme::rx))
    {
    }

    void paint(QPainter *p, const QStyleOptionViewItem &opt, const QModelIndex &index) const override
    {
        using Theme::px;
        const bool latest = index.row() == 0;
        const QRect row = opt.rect;
        const int cy = row.center().y();
        const int left = row.left() + px(42);
        const int right = row.right() - px(25);
        p->save();
        p->setClipRect(row);
        p->fillRect(row, opt.state & QStyle::State_MouseOver ? Theme::panel : Theme::scope);
        p->fillRect(row.x(), row.bottom(), row.width(), 1, Theme::edge);
        if (latest)
            p->fillRect(row.x(), row.y(), px(3), row.height() - 1, Theme::rx);
        p->drawPixmap(row.left() + px(10), cy - m_folder.height() / 2, latest ? m_latest : m_folder);

        // Align the count column independently of the clock and its collision suffix.
        const auto count = index.data(kCount).toString();
        const auto date = index.data(kDate).toString();
        p->setFont(Theme::display(px(12)));
        const int countWidth = p->fontMetrics().horizontalAdvance(count) + px(4);
        const int room = std::max(0, right - left - countWidth - px(5));
        p->setPen(Theme::paper);
        p->drawText(right - countWidth, cy - px(latest ? 19 : 10), countWidth, px(21),
                    Qt::AlignRight | Qt::AlignVCenter, count);
        if (latest) {
            p->setPen(Theme::rx);
            p->setFont(Theme::display(px(10)));
            p->drawText(right - countWidth, cy + px(1), countWidth, px(17),
                        Qt::AlignRight | Qt::AlignVCenter, tr("LATEST"));
        }
        p->setFont(Theme::display(px(15)));
        p->setPen(Theme::paper);
        p->drawText(left, cy - px(20), room, px(22), Qt::AlignLeft | Qt::AlignVCenter,
                    p->fontMetrics().elidedText(index.data(kTitle).toString(), Qt::ElideMiddle, room));
        p->setFont(Theme::mono(px(11)));
        p->setPen(Theme::muted);
        p->drawText(left, cy + px(2), right - left - (latest ? px(45) : 0), px(18),
                    Qt::AlignLeft | Qt::AlignVCenter, date);
        const auto x = row.right() - px(10);
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(QPen(Theme::muted, px(1)));
        p->drawPolyline(QPolygon{QPoint(x - px(4), cy - px(4)), QPoint(x, cy),
                                 QPoint(x - px(4), cy + px(4))});
        p->restore();
    }

private:
    QPixmap m_folder, m_latest;
};

QString sessionTitle(const Session &session)
{
    const auto name = session.name();
    const auto local = session.created().toLocalTime();
    const auto stamp = local.toString("'Session_'yyyy-MM-dd_HH-mm-ss");
    if (!local.isValid() || !name.startsWith(stamp))
        return name;
    // Multiple sessions can start in one second. Keep their numeric suffix.
    const auto suffix = name.mid(stamp.size());
    if (suffix.isEmpty())
        return local.toString("HH:mm:ss");
    bool numeric = false;
    suffix.mid(1).toUInt(&numeric);
    if (!suffix.startsWith('_') || !numeric)
        return name;
    return local.toString("HH:mm:ss") + "  /  " + suffix.mid(1);
}

QString sessionDate(const Session &session)
{
    return session.created().toLocalTime().toString("dd MMM yyyy");
}
} // namespace

QString SessionList::displayName(const Session &session)
{
    return (sessionTitle(session) + "   " + sessionDate(session)).trimmed();
}

SessionList::SessionList(SessionStore *store, QWidget *parent)
    : QWidget(parent), m_store(store), m_list(new QListWidget(this)),
      m_empty(new QWidget(this))
{
    m_list->setSelectionMode(QAbstractItemView::NoSelection);
    m_list->setCursor(Qt::PointingHandCursor);
    m_list->setItemDelegate(new SessionDelegate(m_list));
    m_list->setUniformItemSizes(true);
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
        const auto title = sessionTitle(*session);
        const auto date = sessionDate(*session);
        const auto countText = count == 1 ? tr("1 recording") : tr("%1 recordings").arg(count);
        auto *item = new QListWidgetItem(title + "  " + date + "  " + countText, m_list);
        item->setData(Qt::UserRole, dir);
        item->setData(kTitle, title);
        item->setData(kDate, date);
        item->setData(kCount, countText);
        item->setToolTip(session->name());
        item->setSizeHint(QSize(0, Theme::px(54)));
    }
    m_empty->setVisible(!m_list->count());
    m_list->setVisible(m_list->count() > 0);
    emit sessionsAvailable(m_list->count() > 0);
}

} // namespace duality
