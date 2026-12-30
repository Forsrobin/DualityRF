#include "ui/programs/FobProgram.h"

#include "ui/panels/CapturePanel.h"
#include "ui/panels/ProgramLayout.h"
#include "ui/panels/SessionList.h"
#include "ui/panels/TransmitPanel.h"
#include "ui/widgets/SpectrumWidget.h"
#include "ui/widgets/WaterfallWidget.h"

namespace duality {

FobProgram::FobProgram(SessionStore *store, QWidget *parent)
    : QWidget(parent)
    , m_capturePanel(new CapturePanel(this))
    , m_transmitPanel(new TransmitPanel(this))
    , m_sessionList(new SessionList(store, this))
    , m_spectrumView(new SpectrumWidget(this))
    , m_waterfallView(new WaterfallWidget(this))
{
    ProgramLayout::receiver(this,
                            {{tr("CAPTURE"), m_capturePanel}, {tr("CONCURRENT TX"), m_transmitPanel},
                             {tr("SESSIONS"), m_sessionList, false}},
                            m_spectrumView, m_waterfallView);
}

} // namespace duality
