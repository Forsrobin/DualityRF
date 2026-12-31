#include "ui/programs/DevicesProgram.h"

#include "sdr/DeviceManager.h"
#include "ui/Theme.h"
#include "ui/components/DeviceSection.h"
#include "ui/components/ScanIndicator.h"
#include "ui/panels/ProgramLayout.h"

#include <QAbstractButton>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QVariantAnimation>
#include <QVBoxLayout>

#include <algorithm>

namespace duality {
namespace {

// Use a full-width switch with an explanation on DSI. The smaller panel
// keeps all three controls within reach in a single row.
class CorrectionSwitch final : public QAbstractButton {
public:
    CorrectionSwitch(const QString &label, const QString &hint, QWidget *parent)
        : QAbstractButton(parent)
    {
        setText(label);
        setAccessibleDescription(hint);
        setToolTip(hint);
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        m_slide.setDuration(140);
        m_slide.setEasingCurve(QEasingCurve::OutCubic);
        connect(&m_slide, &QVariantAnimation::valueChanged, this, [this] { update(); });
        connect(this, &QAbstractButton::toggled, this, [this](bool on) {
            if (!isVisible())
                return;
            m_slide.stop();
            m_slide.setStartValue(on ? 0. : 1.);
            m_slide.setEndValue(on ? 1. : 0.);
            m_slide.start();
        });
    }

    QSize sizeHint() const override { return Theme::kSpi ? QSize(90, 54) : QSize(300, 58); }

    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.fillRect(rect(), isDown() ? Theme::pressed : Theme::panel);
        p.setPen(hasFocus() && testAttribute(Qt::WA_KeyboardFocusChange)
                     ? Theme::accent : Theme::edge);
        p.drawRect(rect().adjusted(0, 0, -1, -1));
        p.setPen(Theme::paper);
        if (Theme::kSpi) {
            p.setFont(Theme::display(11));
            p.drawText(0, 3, width(), 20, Qt::AlignCenter, text());
        } else {
            p.setFont(Theme::display(15));
            p.drawText(13, 6, width() - 105, 22, Qt::AlignVCenter, text());
            p.setPen(Theme::muted);
            p.setFont(font());
            p.drawText(13, 27, width() - 105, 22, Qt::AlignVCenter, accessibleDescription());
        }
        const int x = Theme::kSpi ? width() / 2 - 17 : width() - 51;
        const int y = Theme::kSpi ? 27 : height() / 2 - 10;
        if (!Theme::kSpi) {
            p.setFont(Theme::mono(12));
            p.setPen(isChecked() ? Theme::rx : Theme::muted);
            p.drawText(x - 42, y, 34, 20, Qt::AlignRight | Qt::AlignVCenter,
                       isChecked() ? tr("ON") : tr("OFF"));
        }
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(isChecked() ? Theme::rx : Theme::edge);
        p.drawRoundedRect(x, y, 36, 20, 10, 10);
        p.setBrush(isChecked() ? Theme::base : Theme::paper);
        const qreal position = m_slide.state() == QAbstractAnimation::Running
            ? m_slide.currentValue().toReal() : (isChecked() ? 1. : 0.);
        p.drawEllipse(QPoint(x + 10 + qRound(16 * position), y + 10), 7, 7);
    }

private:
    QVariantAnimation m_slide;
};
} // namespace

DevicesProgram::DevicesProgram(DeviceManager *manager, QWidget *parent)
    : QWidget(parent)
    , m_scanLayout(new QBoxLayout(QBoxLayout::TopToBottom))
    , m_scan(new ScanIndicator(this))
    , m_title(new QLabel(this))
    , m_hint(new QLabel(this))
    , m_scanButton(new QPushButton(this))
    , m_rx(new DeviceSection(DeviceSection::Role::Receiver, this))
    , m_tx(new DeviceSection(DeviceSection::Role::Transmitter, this))
{
    auto *root = new QVBoxLayout(this);
    const int gap = Theme::kSpi ? 6 : 12;
    root->setContentsMargins(gap, gap, gap, gap);
    root->setSpacing(gap);

    m_title->setObjectName("deviceScanTitle");
    m_hint->setObjectName("deviceScanHint");
    m_scanButton->setObjectName("deviceScan");
    m_scanButton->setCursor(Qt::PointingHandCursor);
    Theme::setRole(m_scanButton, "primary");
    auto *summary = new QVBoxLayout;
    summary->setSpacing(2);
    summary->addWidget(m_title);
    summary->addWidget(m_hint);
    m_scanLayout->addWidget(m_scan, 0, Qt::AlignCenter);
    m_scanLayout->addLayout(summary);
    m_scanLayout->addWidget(m_scanButton);
    auto *scanPanel = new QWidget(this);
    scanPanel->setLayout(m_scanLayout);
    m_scanLayout->setContentsMargins(0, 0, 0, 0);
    root->addWidget(scanPanel);

    auto *devices = new QWidget;
    auto *list = new QVBoxLayout(devices);
    list->setContentsMargins(0, 0, 0, 0);
    list->setSpacing(gap);
    list->addWidget(m_rx);
    list->addWidget(m_tx);
    if (!Theme::kSpi) {
        auto *note = new QLabel(tr("Set transmit frequency and gain in each app."), devices);
        note->setObjectName("deviceNote");
        list->addWidget(note);
    }
    list->addStretch();
    m_scroll = ProgramLayout::scroll(devices);
    root->addWidget(m_scroll, 1);
    connect(m_rx, &DeviceSection::selectionChanged, this, &DevicesProgram::selectionChanged);
    connect(m_tx, &DeviceSection::selectionChanged, this, &DevicesProgram::selectionChanged);

    auto *heading = new QHBoxLayout;
    auto *label = new QLabel(tr("RX CORRECTIONS"), this);
    Theme::setRole(label, "section");
    label->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    heading->addWidget(label, 1);
    auto *note = new QLabel(tr("Applies on next RX start"), this);
    note->setObjectName("deviceNote");
    note->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    heading->addWidget(note);
    root->addLayout(heading);
    auto *switches = new QBoxLayout(Theme::kSpi ? QBoxLayout::LeftToRight : QBoxLayout::TopToBottom);
    switches->setSpacing(4);
    root->addLayout(switches);
    const auto option = [this, switches](const QString &name, const QString &hint,
                                         const QString &key, bool RxCorrections::*field) {
        auto *button = new CorrectionSwitch(name, hint, this);
        m_corrections.*field = QSettings().value(key, m_corrections.*field).toBool();
        button->setChecked(m_corrections.*field);
        connect(button, &QAbstractButton::toggled, this, [this, key, field](bool enabled) {
            m_corrections.*field = enabled;
            QSettings().setValue(key, enabled);
        });
        switches->addWidget(button);
    };
    option(tr("Remove DC offset"), tr("Suppress the spike at the tuning centre."),
           "devices/removeDc", &RxCorrections::removeDc);
    option(tr("Balance I/Q"), tr("Reduce mirror signals caused by I/Q mismatch."),
           "devices/balanceIq", &RxCorrections::balanceIq);
    option(tr("Offset tuning"), tr("Shift the tuner to protect the centre frequency."),
           "devices/offsetTuning", &RxCorrections::offsetTuning);

    connect(m_scanButton, &QPushButton::clicked, manager, &DeviceManager::rescan);
    connect(manager, &DeviceManager::scanStarted, this, [this] { showScan(true); });
    connect(manager, &DeviceManager::devicesChanged, this, &DevicesProgram::onDevicesChanged);
    showScan(false);
}

void DevicesProgram::showScan(bool scanning)
{
    const bool empty = m_count == 0;
    m_scroll->setVisible(!empty);
    m_scroll->setEnabled(!scanning);
    m_scanLayout->setDirection(empty ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    m_scanLayout->parentWidget()->setSizePolicy(QSizePolicy::Expanding,
        empty ? QSizePolicy::Expanding : QSizePolicy::Fixed);
    m_scanLayout->setStretch(1, empty ? 0 : 1);
    m_scanLayout->setSpacing(Theme::kSpi ? 6 : 14);
    m_scanLayout->setAlignment(empty ? Qt::AlignCenter : Qt::Alignment{});
    const int side = empty ? (Theme::kSpi ? 106 : 192) : Theme::px(46);
    m_scan->setFixedSize(side, side);
    using State = ScanIndicator::State;
    m_scan->setState(scanning ? State::Scanning : empty ? State::Empty : State::Ready);
    m_scanButton->setEnabled(!scanning);
    m_scanButton->setText(scanning ? tr("SCANNING…") : m_scanned ? tr("RESCAN") : tr("SCAN FOR DEVICES"));
    m_scanButton->setFixedWidth(Theme::px(empty ? 210 : 92));
    m_title->setAlignment(empty ? Qt::AlignCenter : Qt::AlignLeft);
    m_hint->setAlignment(m_title->alignment());
    if (scanning) {
        m_title->setText(tr("SEARCHING"));
        m_hint->setText(tr("Checking attached radios…"));
    } else if (empty) {
        m_title->setText(m_scanned ? tr("NO RADIOS FOUND") : tr("FIND RADIOS"));
        m_hint->setText(tr("Connect a USB radio and scan."));
    } else {
        m_title->setText(m_count == 1 ? tr("1 RADIO FOUND") : tr("%1 RADIOS FOUND").arg(m_count));
        m_hint->setText(tr("Choose a radio for each role."));
    }
}

void DevicesProgram::onDevicesChanged(const QVector<DeviceInfo> &devices)
{
    m_scanned = true;
    m_count = std::count_if(devices.cbegin(), devices.cend(), [](const DeviceInfo &d) {
        return d.canReceive || d.canTransmit;
    });
    m_rx->setDevices(devices);
    m_tx->setDevices(devices);
    showScan(false);
    emit selectionChanged();
}

std::optional<DeviceInfo> DevicesProgram::selectedRx() const { return m_rx->selected(); }
std::optional<DeviceInfo> DevicesProgram::selectedTx() const { return m_tx->selected(); }

void DevicesProgram::focusReceiver() { m_scroll->verticalScrollBar()->setValue(0); }
void DevicesProgram::focusTransmitter() { m_scroll->verticalScrollBar()->setValue(m_tx->y()); }

} // namespace duality
