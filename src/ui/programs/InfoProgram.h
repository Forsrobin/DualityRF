#pragma once

#include <QWidget>

namespace duality {

// About page with version, features and links to the project.
class InfoProgram : public QWidget {
    Q_OBJECT
public:
    explicit InfoProgram(QWidget *parent = nullptr);
};

} // namespace duality
