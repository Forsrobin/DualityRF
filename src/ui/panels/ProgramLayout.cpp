#include "ui/panels/ProgramLayout.h"
#include "ui/Theme.h"
#include "ui/components/HazardButton.h"
#include "ui/components/Motion.h"
#include "ui/panels/VizPanel.h"
#include "ui/widgets/SpectrumWidget.h"
#include "ui/widgets/WaterfallWidget.h"

#include <QButtonGroup>
#include <QEvent>
#include <QFormLayout>
#include <QScrollArea>
#include <QScroller>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace duality::ProgramLayout {

namespace {
// The DSI display can show a full form and a plot together. Let a shorter
// form give the plot its spare space, including after a mode change.
class ReceiverPanels final : public QStackedWidget {
public:
    explicit ReceiverPanels(QWidget *parent) : QStackedWidget(parent)
    {
        connect(this, &QStackedWidget::currentChanged, this, &ReceiverPanels::fitForm);
    }

    int addPage(const Page &page)
    {
        if (!page.wrapInScrollArea)
            return addWidget(page.panel);
        if (!Theme::kSpi)
            page.panel->installEventFilter(this);
        return addWidget(ProgramLayout::scroll(page.panel));
    }

private:
    void fitForm()
    {
        if (!currentWidget())
            return;
        const auto *area = qobject_cast<QScrollArea *>(currentWidget());
        // A compact readout can cap its own height on either panel. Lists
        // and scrolling SPI forms still get the remaining space.
        const int limit = area && !Theme::kSpi ? area->widget()->sizeHint().height()
                                              : currentWidget()->maximumHeight();
        if (maximumHeight() != limit)
            setMaximumHeight(limit);
    }

    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::LayoutRequest || event->type() == QEvent::Show)
            fitForm();
        return QStackedWidget::eventFilter(watched, event);
    }
};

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
    if (!Theme::kSpi) {
        if (auto *form = qobject_cast<QFormLayout *>(body->layout())) {
            form->setContentsMargins(8, 6, 8, 6);
            form->setVerticalSpacing(4);
        }
    }
    auto *area = new QScrollArea;
    area->setWidget(body);
    area->setWidgetResizable(true);
    area->setFrameShape(QFrame::NoFrame);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QScroller::grabGesture(area->viewport(), QScroller::TouchGesture);
    return area;
}

QButtonGroup *receiver(QWidget *program, std::initializer_list<Page> pages,
                       SpectrumWidget *spectrum, WaterfallWidget *waterfall, QWidget *footer)
{
    auto *layout = column(program);
    auto *panels = new ReceiverPanels(program);
    auto *bar = new QWidget(program);
    bar->setObjectName(QStringLiteral("panelTabBar"));
    auto *row = new QHBoxLayout(bar);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(1);
    auto *group = new QButtonGroup(bar);
    for (const auto &page : pages) {
        const int index = panels->addPage(page);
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
    layout->addWidget(panels, Theme::kSpi ? 3 : 4);
    if (footer)
        layout->addWidget(footer);
    spectrum->setMinimumHeight(78);
    waterfall->setMinimumHeight(78);
    layout->addWidget(new VizPanel(waterfall, spectrum, program), 2);
    return group;
}

void dualPlot(QWidget *program, QWidget *controls, HazardButton *trigger,
              SpectrumWidget *spectrum, WaterfallWidget *waterfall, QWidget *status)
{
    auto *layout = column(program);
    layout->addWidget(scroll(controls), Theme::kSpi ? 5 : 6);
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
