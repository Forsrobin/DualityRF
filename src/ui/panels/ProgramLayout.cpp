#include "ui/panels/ProgramLayout.h"
#include "ui/components/HazardButton.h"
#include "ui/components/Motion.h"
#include "ui/panels/VizPanel.h"
#include "ui/widgets/SpectrumWidget.h"
#include "ui/widgets/WaterfallWidget.h"

#include <QButtonGroup>
#include <QScrollArea>
#include <QScroller>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace duality::ProgramLayout {

namespace {
QVBoxLayout *column(QWidget *program)
{
    auto *layout = new QVBoxLayout(program);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    return layout;
}
} // namespace

QScrollArea *scroll(QWidget *body)
{
    auto *area = new QScrollArea;
    area->setWidget(body);
    area->setWidgetResizable(true);
    area->setFrameShape(QFrame::NoFrame);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QScroller::grabGesture(area->viewport(), QScroller::TouchGesture);
    return area;
}

void receiver(QWidget *program, std::initializer_list<Page> pages,
              SpectrumWidget *spectrum, WaterfallWidget *waterfall)
{
    auto *layout = column(program);
    auto *panels = new QStackedWidget(program);
    auto *bar = new QWidget(program);
    bar->setObjectName(QStringLiteral("panelTabBar"));
    auto *row = new QHBoxLayout(bar);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(1);
    auto *group = new QButtonGroup(bar);
    for (const auto &page : pages) {
        const int index = panels->addWidget(page.wrapInScrollArea ? scroll(page.panel) : page.panel);
        auto *button = new QPushButton(page.name, bar);
        button->setCheckable(true);
        button->setChecked(index == 0);
        button->setCursor(Qt::PointingHandCursor);
        group->addButton(button, index);
        row->addWidget(button, 1);
    }
    QObject::connect(group, &QButtonGroup::idClicked, panels, [panels](int index) {
        Motion::switchPage(panels, panels->widget(index), index < panels->currentIndex());
    });
    bar->setVisible(pages.size() > 1);
    layout->addWidget(bar);
    layout->addWidget(panels, 3);
    spectrum->setMinimumHeight(78);
    waterfall->setMinimumHeight(78);
    layout->addWidget(new VizPanel(waterfall, spectrum, program), 2);
}

void dualPlot(QWidget *program, QWidget *controls, HazardButton *trigger,
              SpectrumWidget *spectrum, WaterfallWidget *waterfall, QWidget *status)
{
    auto *layout = column(program);
    layout->addWidget(scroll(controls), 5);
    if (status)
        layout->addWidget(status);
    trigger->setAlwaysHazard(true);
    layout->addWidget(trigger);
    spectrum->setMinimumHeight(82);
    waterfall->setMinimumHeight(60);
    layout->addWidget(spectrum, 3);
    layout->addWidget(waterfall, 2);
}

} // namespace duality::ProgramLayout
