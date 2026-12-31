#pragma once

#include <QString>

class QWidget;
class QLineEdit;

namespace duality::TouchDialogs {

bool editText(QLineEdit *field, const QString &title);
bool confirmReplace(QWidget *parent, const QString &message);
QString chooseIqFile(QWidget *parent, const QString &currentPath);
bool confirmDelete(QWidget *parent, const QString &title, const QString &message);

} // namespace duality::TouchDialogs
