#pragma once

#include <QAbstractButton>

namespace duality {

class DeviceBadge : public QAbstractButton {
    Q_OBJECT
public:
    enum class Direction { Rx, Tx };
    explicit DeviceBadge(Direction direction, QWidget *parent = nullptr);
    void setDeviceName(const QString &name);
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *) override;

private:
    Direction m_direction;
    QString m_name;
};

} // namespace duality
