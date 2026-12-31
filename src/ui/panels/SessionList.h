#pragma once

#include "storage/SessionStore.h"

#include <QWidget>

class QListWidget;

namespace duality {

// Shared session browser for FOB, CAPTURE and SESSIONS.
// Group the local time and date separately from the recording count.
// Tapping a row asks the shell to open the full SESSIONS
// management program on that session (this widget does no editing itself).
class SessionList : public QWidget {
    Q_OBJECT
public:
    explicit SessionList(SessionStore *store, QWidget *parent = nullptr);

    void refresh();
    static QString displayName(const Session &session);

signals:
    void sessionActivated(const QString &sessionDir);
    void sessionsAvailable(bool available);

protected:
    void showEvent(QShowEvent *event) override;

private:
    SessionStore *m_store;
    QListWidget *m_list;
    QWidget *m_empty;
};

} // namespace duality
