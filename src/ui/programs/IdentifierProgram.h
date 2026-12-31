#pragma once

#include "dsp/IdentifierScan.h"
#include <QWidget>

class QComboBox;
class QPushButton;
class QSpinBox;

namespace duality {

class IdentifierScope;

class IdentifierProgram : public QWidget {
    Q_OBJECT
public:
    explicit IdentifierProgram(QWidget *parent = nullptr);
    static QString infoText();
    StreamParams streamParams() const;
    float thresholdDb() const;
    void setScan(const IdentifierScan &scan);

signals:
    void startRequested();
    void stopRequested();
    void resetRequested();

private:
    QComboBox *m_band;
    QSpinBox *m_threshold;
    IdentifierScope *m_scope;
    QWidget *m_setup;
    QPushButton *m_start;
    QPushButton *m_reset;
    QPushButton *m_stop;
};

} // namespace duality
