#pragma once

#include "ui/components/Artwork.h"

#include <QWidget>

class QAbstractButton;
class QGridLayout;
class QLabel;
class QTimer;

namespace duality {

class DeviceBadge;

class HomePage : public QWidget {
    Q_OBJECT
public:
    explicit HomePage(QWidget *parent = nullptr);
    QAbstractButton *addProgram(const QString &name, Art::Glyph glyph);
    void setTxName(const QString &name);
    void setRxName(const QString &name);

signals:
    void settingsRequested();
    void exitRequested();
    void txClicked();
    void rxClicked();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void showEvent(QShowEvent *) override;
    void hideEvent(QHideEvent *) override;

private:
    void updateClock();

    QGridLayout *m_grid;
    int m_tileHeight = 0;
    QLabel *m_clock;
    QTimer *m_tick;
    DeviceBadge *m_txBadge;
    DeviceBadge *m_rxBadge;
};

} // namespace duality
