#include "ui/programs/FobProgram.h"

#include "ui/Theme.h"
#include "ui/components/Artwork.h"
#include "ui/components/TransmissionNotice.h"
#include "ui/panels/CapturePanel.h"
#include "ui/panels/ProgramLayout.h"
#include "ui/panels/SessionList.h"
#include "ui/panels/TransmitPanel.h"
#include "ui/widgets/ReceiveDisplay.h"
#include "ui/widgets/SpectrumWidget.h"
#include "ui/widgets/WaterfallWidget.h"

#include <QButtonGroup>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace duality {
namespace {

enum Tab { Live, Tuning, Transmit, Sessions };

class ReceiveAction final : public QPushButton {
public:
    ReceiveAction(bool record, QWidget *parent)
        : QPushButton(record ? tr("RECORD") : tr("MONITOR"), parent)
        , m_record(record)
        , m_hint(record ? tr("Auto-save signals") : tr("No recording"))
    {
        setAccessibleDescription(m_hint);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setCursor(Qt::PointingHandCursor);
    }

private:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        const auto color = m_record ? Theme::accent : Theme::rx;
        const QColor ink = !isEnabled() ? Theme::muted
                           : isDown() || m_record ? Theme::base : color;
        const QColor fill = !isEnabled() ? Theme::panel
                            : isDown() ? Theme::paper
                            : m_record ? color : Theme::faded(color, 32);
        p.fillRect(rect(), fill);
        p.setPen(isEnabled() ? color : Theme::edge);
        p.drawRect(rect().adjusted(0, 0, -1, -1));
        const int cy = height() / 2;
        const int cx = Theme::kSpi ? 22 : 34;
        const int size = Theme::kSpi ? 24 : 34;
        p.setRenderHint(QPainter::Antialiasing);
        if (m_record) {
            p.setPen(QPen(ink, 2));
            p.drawEllipse(QPoint(cx, cy), size / 2 - 2, size / 2 - 2);
            p.setBrush(ink);
            p.drawEllipse(QPoint(cx, cy), size / 5, size / 5);
        } else {
            p.drawPixmap(cx - size / 2, cy - size / 2, Art::icon(Art::Glyph::Looking, size, ink));
        }
        const int x = 2 * cx - 1;
        p.setPen(ink);
        p.setFont(Theme::display(Theme::kSpi ? 14 : 18));
        p.drawText(x, 0, width() - x, cy + 2, Qt::AlignBottom, text());
        p.setFont(Theme::display(Theme::kSpi ? 11 : 13));
        p.drawText(x, cy + 1, width() - x, cy - 1, Qt::AlignTop, m_hint);
    }

    bool m_record;
    QString m_hint;
};

} // namespace

FobProgram::FobProgram(SessionStore *store, QWidget *parent)
    : QWidget(parent)
    , m_capturePanel(new CapturePanel(this))
    , m_transmitPanel(new TransmitPanel(this))
    , m_sessionList(new SessionList(store, this))
    , m_spectrumView(new SpectrumWidget(this))
    , m_waterfallView(new WaterfallWidget(this))
    , m_display(new ReceiveDisplay(this))
    , m_actions(new QStackedWidget(this))
    , m_txStatus(new TransmissionNotice(this))
{
    auto *live = new QWidget(this);
    auto *column = new QVBoxLayout(live);
    const int pad = Theme::kSpi ? 6 : 10;
    column->setContentsMargins(pad, pad, pad, 0);
    column->addWidget(m_display);
    live->setMaximumHeight(m_display->sizeHint().height() + pad);

    // Keep Stop in the same footprint and outside every scroll viewport.
    auto *start = new QWidget(m_actions);
    auto *row = new QHBoxLayout(start);
    row->setContentsMargins(0, 0, 0, 0);
    row->setSpacing(pad);
    auto *monitor = new ReceiveAction(false, start);
    auto *record = new ReceiveAction(true, start);
    row->addWidget(monitor, 1);
    row->addWidget(record, 1);
    auto *stop = new QPushButton(tr("STOP"), m_actions);
    stop->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    Theme::setRole(stop, "stop");
    QPixmap square(Theme::px(20), Theme::px(14));
    square.fill(Qt::transparent);
    QPainter(&square).fillRect(0, 0, square.height(), square.height(), Theme::base);
    stop->setIcon(square);
    stop->setIconSize(square.size());
    m_actions->setFixedHeight(Theme::kSpi ? 48 : 64);
    m_actions->addWidget(start);
    m_actions->addWidget(stop);

    auto *tx = new QWidget(this);
    auto *settings = new QVBoxLayout(tx);
    settings->setContentsMargins(pad, 4, pad, 4);
    auto *heading = new QLabel(tr("CONCURRENT TX"), tx);
    Theme::setRole(heading, "tx");
    settings->addWidget(heading);
    settings->addWidget(m_transmitPanel);
    settings->addWidget(m_capturePanel->transmitOptions());
    settings->addStretch();

    auto *footer = new QWidget(this);
    auto *controls = new QVBoxLayout(footer);
    controls->setContentsMargins(pad, pad, pad, pad);
    controls->setSpacing(pad);
    controls->addWidget(m_actions);
    controls->addWidget(m_txStatus);
    m_tabs = ProgramLayout::receiver(this,
                                    {{tr("LIVE"), live, false}, {tr("TUNING"), m_capturePanel},
                                     {tr("TX"), tx}, {tr("SESSIONS"), m_sessionList, false}},
                                    m_spectrumView, m_waterfallView, footer);

    connect(monitor, &QPushButton::clicked, this, [this] {
        m_recordRequested = false;
        emit monitorRequested();
    });
    connect(record, &QPushButton::clicked, this, [this] {
        m_recordRequested = true;
        emit recordRequested();
    });
    connect(stop, &QPushButton::clicked, this, &FobProgram::stopRequested);
    connect(m_tabs, &QButtonGroup::idToggled, this, [this](int tab, bool checked) {
        if (checked)
            m_actions->setVisible(m_running || tab == Live);
    });
    connect(m_capturePanel, &CapturePanel::runningChanged, this, &FobProgram::setRunning);
    connect(m_capturePanel, &CapturePanel::paramsChanged, this, &FobProgram::updateIdle);
    connect(m_transmitPanel, &TransmitPanel::enabledChanged, this, &FobProgram::updateTxStatus);
    connect(m_capturePanel, &CapturePanel::txOptionsChanged, this, &FobProgram::updateTxStatus);
    setDevicesAvailable(false, false);
    setRunning(false);
}

void FobProgram::setDevicesAvailable(bool receiver, bool transmitter)
{
    m_hasReceiver = receiver;
    if (!transmitter) {
        m_transmitPanel->setTransmitEnabled(false);
        if (m_tabs->checkedId() == Transmit)
            m_tabs->button(Live)->click();
    }
    auto *tab = m_tabs->button(Transmit);
    tab->setEnabled(transmitter);
    tab->setText(transmitter ? tr("TX") : tr("TX LOCKED"));
    m_transmitPanel->setEnabled(transmitter);
    m_capturePanel->setTransmitterAvailable(transmitter);
    updateTxStatus();
    updateIdle();
}

void FobProgram::updateIdle()
{
    if (m_running)
        return;
    m_actions->widget(0)->setEnabled(m_hasReceiver);
    m_display->setState(m_hasReceiver ? ReceiveDisplay::State::Ready :
                                        ReceiveDisplay::State::NoReceiver,
                        m_capturePanel->streamParams());
}

void FobProgram::setRunning(bool running)
{
    m_running = running;
    m_actions->setCurrentIndex(running ? 1 : 0);
    m_actions->setVisible(running || m_tabs->checkedId() == Live);
    if (!running) {
        updateIdle();
        return;
    }
    auto state = m_recordRequested ? ReceiveDisplay::State::Recording :
                                     ReceiveDisplay::State::Monitoring;
    if (m_transmitPanel->transmitEnabled() || m_capturePanel->replayMode())
        state = ReceiveDisplay::State::Active;
    m_display->setState(state, m_capturePanel->streamParams());
}

void FobProgram::updateTxStatus()
{
    using Tx = TransmissionNotice::Tx;
    const bool enabled = m_transmitPanel->transmitEnabled();
    const bool replay = m_capturePanel->replayMode();
    const auto tx = !m_tabs->button(Transmit)->isEnabled() ? Tx::Locked
                    : enabled ? Tx::Enabled : Tx::Off;
    m_txStatus->setState(tx, replay);
    if (m_running && (enabled || replay))
        m_display->suspendMeter();
}

} // namespace duality
