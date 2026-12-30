#include "ui/programs/CaptureProgram.h"

#include "ui/panels/CaptureControlPanel.h"
#include "ui/panels/ProgramLayout.h"
#include "ui/panels/SessionList.h"
#include "ui/widgets/SpectrumWidget.h"
#include "ui/widgets/WaterfallWidget.h"

namespace duality {

CaptureProgram::CaptureProgram(SessionStore *store, QWidget *parent)
    : QWidget(parent)
    , m_capturePanel(new CaptureControlPanel(this))
    , m_sessionList(new SessionList(store, this))
    , m_spectrumView(new SpectrumWidget(this))
    , m_waterfallView(new WaterfallWidget(this))
{
    ProgramLayout::receiver(this,
                            {{tr("CAPTURE"), m_capturePanel}, {tr("SESSIONS"), m_sessionList, false}},
                            m_spectrumView, m_waterfallView);
}

} // namespace duality
