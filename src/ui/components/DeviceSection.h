#pragma once

#include "sdr/DeviceInfo.h"

#include <QWidget>
#include <optional>

class QButtonGroup;
class QLabel;
class QPushButton;
class QVBoxLayout;

namespace duality {

// Independent role selections. A single radio can appear in both sections.
class DeviceSection final : public QWidget {
    Q_OBJECT
public:
    enum class Role { Receiver, Transmitter };
    explicit DeviceSection(Role role, QWidget *parent = nullptr);

    void setDevices(const QVector<DeviceInfo> &devices);
    std::optional<DeviceInfo> selected() const;

signals:
    void selectionChanged();

private:
    void saveSelection();

    const Role m_role;
    const QString m_key;
    QButtonGroup *m_group;
    QPushButton *m_clear;
    QLabel *m_empty;
    QVBoxLayout *m_list;
    QVector<DeviceInfo> m_devices;
};

} // namespace duality
