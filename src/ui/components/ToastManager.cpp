#include "ui/components/ToastManager.h"
#include "ui/components/Motion.h"

#include <QEvent>
#include <QLabel>
#include <QPropertyAnimation>
#include <QStatusBar>
#include <QTimer>
#include <QWidget>

namespace duality {

ToastManager::ToastManager(QWidget *host, QObject *parent)
    : QObject(parent)
    , m_host(host)
{
    if (m_host)
        m_host->installEventFilter(this);
}

void ToastManager::show(const QString &message, int durationMs)
{
    if (!m_host)
        return;

    auto *toast = new QLabel(message, m_host);
    toast->setObjectName(QStringLiteral("toast"));
    toast->setAttribute(Qt::WA_TransparentForMouseEvents);
    toast->setTextFormat(Qt::PlainText);
    toast->setWordWrap(true);
    toast->setMaximumWidth(m_host->width() - 16);
    toast->adjustSize();
    toast->show();
    toast->raise();
    // Limit overlay work during a burst of events. The guarded pointer also
    // handles eviction before the expiry timer fires.
    if (m_toasts.size() >= 3)
        delete m_toasts.takeFirst().data();
    m_toasts.append(toast);
    reposition();
    Motion::slideIn(toast, 10);
    QTimer::singleShot(durationMs, this, [this, label = QPointer<QLabel>(toast)] {
        if (!label)
            return;
        m_toasts.removeAll(label);
        label->deleteLater();
        reposition();
    });
}

bool ToastManager::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_host && event->type() == QEvent::Resize)
        reposition();
    return QObject::eventFilter(watched, event);
}

void ToastManager::reposition()
{
    if (!m_host)
        return;

    constexpr int margin = 8;
    constexpr int spacing = 6;

    // Keep clear of the status bar if the host has one.
    int bottom = m_host->height();
    if (auto *statusBar = m_host->findChild<QStatusBar *>())
        bottom -= statusBar->height();

    // Newest toast at the very bottom, older ones stacked above it.
    int y = bottom - margin;
    for (int i = m_toasts.size() - 1; i >= 0; --i) {
        QLabel *toast = m_toasts[i];
        if (!toast)
            continue;
        // An earlier entrance animation may still be targeting the bottom slot.
        for (auto *motion : toast->findChildren<QPropertyAnimation *>())
            motion->stop();
        y -= toast->height();
        toast->move(m_host->width() - toast->width() - margin, y);
        toast->raise();
        y -= spacing;
    }
}

} // namespace duality
