#pragma once

#include <QWidget>

namespace duality {

class SettingsPage final : public QWidget {
    Q_OBJECT
public:
    explicit SettingsPage(QWidget *parent = nullptr);

signals:
    void sessionsRequested();
    void debugRequested();
    void aboutRequested();
};

} // namespace duality
