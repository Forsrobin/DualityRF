#pragma once

class QStackedWidget;
class QWidget;

namespace duality::Motion {

void switchPage(QStackedWidget *stack, QWidget *target, bool back = false);
void slideIn(QWidget *widget, int distance);

} // namespace duality::Motion
