#pragma once

#include "storage/RemoteStore.h"

#include <QWidget>
#include <array>

class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class QStackedWidget;

namespace duality {

class CaptureControlPanel;
class RemoteController;
class RemoteKey;
class SpectrumWidget;

class RemoteProgram : public QWidget {
    Q_OBJECT
public:
    explicit RemoteProgram(RemoteController *controller, QWidget *parent = nullptr);
    static QString infoText();
    CaptureControlPanel *controls() const { return m_controls; }
    bool back();

signals:
    void learnRequested(int index, const QString &name);
    void playRequested(int index, double gainDb);
    void message(const QString &text);

private:
    QWidget *buildKeys();
    QWidget *buildSetup();
    void openKey(int index);
    void showKeys();
    void reloadKeys();
    void refresh();
    void updateState();
    void editName();
    void erase();
    void arm();

    RemoteController *m_controller;
    QStackedWidget *m_pages;
    QWidget *m_grid;
    QWidget *m_setup;
    std::array<RemoteKey *, RemoteStore::kKeys> m_keys{};
    QLabel *m_count;
    QLabel *m_hint;
    QPushButton *m_edit;
    QDoubleSpinBox *m_gain;
    QPushButton *m_stop;
    int m_index = -1;
    QLabel *m_heading;
    QLineEdit *m_name;
    QPushButton *m_delete;
    QPushButton *m_arm;
    QScrollArea *m_form;
    CaptureControlPanel *m_controls;
    QWidget *m_live;
    QLabel *m_phase;
    SpectrumWidget *m_spectrum;
};

} // namespace duality
