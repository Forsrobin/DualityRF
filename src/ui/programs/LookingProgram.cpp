#include "ui/programs/LookingProgram.h"

#include "ui/panels/LookingPanel.h"
#include "ui/panels/ProgramLayout.h"
#include "ui/widgets/SpectrumWidget.h"
#include "ui/widgets/WaterfallWidget.h"

namespace duality {

LookingProgram::LookingProgram(QWidget *parent)
    : QWidget(parent)
    , m_panel(new LookingPanel(this))
    , m_spectrumView(new SpectrumWidget(this))
    , m_waterfallView(new WaterfallWidget(this))
{
    ProgramLayout::receiver(this,
                            {{tr("LOOKING"), m_panel}},
                            m_spectrumView, m_waterfallView);
}

} // namespace duality
