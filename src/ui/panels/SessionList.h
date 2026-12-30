#pragma once

#include "storage/SessionStore.h"

#include <QWidget>

class QListWidget;

namespace duality {

// Shared session browser for FOB, CAPTURE and SESSIONS.
// Each row shows the session name, its recording count and creation time. The newest
// session is tagged. Tapping a row asks the shell to open the full SESSIONS
// management program on that session (this widget does no editing itself).
class SessionList : public QWidget {
    Q_OBJECT
public:
    explicit SessionList(SessionStore *store, QWidget *parent = nullptr);

    void refresh();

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
