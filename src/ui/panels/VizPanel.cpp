#include "ui/panels/VizPanel.h"

#include "ui/components/Motion.h"
#include <QButtonGroup>
#include <QHBoxLayout>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace duality {

VizPanel::VizPanel(QWidget *waterfall, QWidget *spectrum, QWidget *parent)
    : QWidget(parent)
    , m_stack(new QStackedWidget(this))
{
    m_stack->addWidget(waterfall); // Mode::Waterfall
    m_stack->addWidget(spectrum);  // Mode::Fft

    // Little two-way switch: exclusive FFT / WATERFALL toggle buttons. FFT is
    // first and the default view.
    auto *fftButton = new QPushButton(tr("FFT"), this);
    auto *wfallButton = new QPushButton(tr("WATERFALL"), this);
    m_group = new QButtonGroup(this);
    m_group->setExclusive(true);
    for (QPushButton *button : {fftButton, wfallButton}) {
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
    }
    m_group->addButton(fftButton, Mode::Fft);
    m_group->addButton(wfallButton, Mode::Waterfall);
    fftButton->setChecked(true);
    m_stack->setCurrentIndex(Mode::Fft);
    connect(m_group, &QButtonGroup::idClicked, this,
            [this](int id) { setMode(static_cast<Mode>(id)); });

    // Full-width border under the switch row, matching the panel tab row.
    auto *switchRow = new QWidget(this);
    switchRow->setObjectName(QStringLiteral("vizSwitchRow"));
    auto *switchLayout = new QHBoxLayout(switchRow);
    switchLayout->setContentsMargins(0, 0, 0, 0);
    switchLayout->setSpacing(1);
    switchLayout->addWidget(fftButton);
    switchLayout->addWidget(wfallButton);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(switchRow);
    layout->addWidget(m_stack, 1);
}

void VizPanel::setMode(Mode mode)
{
    m_group->button(mode)->setChecked(true);
    Motion::switchPage(m_stack, m_stack->widget(mode), mode == Mode::Fft);
}

} // namespace duality
