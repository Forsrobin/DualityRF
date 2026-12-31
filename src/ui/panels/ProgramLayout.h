#pragma once

#include <QString>
#include <initializer_list>

class QButtonGroup;
class QScrollArea;
class QWidget;

namespace duality {
class HazardButton;
class SpectrumWidget;
class WaterfallWidget;

namespace ProgramLayout {

struct Page {
    QString name;
    QWidget *panel;
    // Lists already own a kinetic viewport. Only wrap ordinary form panels.
    bool wrapInScrollArea = true;
};

QScrollArea *scroll(QWidget *body);
// The optional footer stays outside the scrolling pages, above the plots.
QButtonGroup *receiver(QWidget *program, std::initializer_list<Page> pages,
                       SpectrumWidget *spectrum, WaterfallWidget *waterfall,
                       QWidget *footer = nullptr);
void dualPlot(QWidget *program, QWidget *controls, HazardButton *trigger,
              SpectrumWidget *spectrum, WaterfallWidget *waterfall,
              QWidget *status = nullptr);

} // namespace ProgramLayout
} // namespace duality
