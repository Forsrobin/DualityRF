#pragma once

#include <QString>

class QWidget;

namespace duality::TouchDialogs {

QString chooseIqFile(QWidget *parent, const QString &currentPath);
bool confirmDelete(QWidget *parent, const QString &title, const QString &message);

} // namespace duality::TouchDialogs
