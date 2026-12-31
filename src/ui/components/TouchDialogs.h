#pragma once

#include "core/Types.h"
#include <QString>

class QWidget;
class QLineEdit;

namespace duality::TouchDialogs {

void editMorseMessage(QLineEdit *field);
bool editRxCorrections(QWidget *parent, RxCorrections &settings);
QString chooseIqFile(QWidget *parent, const QString &currentPath);
bool confirmDelete(QWidget *parent, const QString &title, const QString &message);

} // namespace duality::TouchDialogs
