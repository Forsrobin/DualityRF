#include "ui/components/DeviceSection.h"

#include "ui/Theme.h"
#include "ui/components/Artwork.h"

#include <QButtonGroup>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QSettings>
#include <QVariantAnimation>
#include <QVBoxLayout>

namespace duality {
namespace {

// Preserve the existing preference key even for half-duplex transceivers.
QString preferenceName(const DeviceInfo &info)
{
    return info.displayName() + (info.fullDuplex() ? QStringLiteral(" [duplex]") : QString());
}

class RadioRow final : public QAbstractButton {
public:
    RadioRow(const DeviceInfo &device, const QColor &ink, QWidget *parent)
        : QAbstractButton(parent), m_ink(ink)
    {
        const auto glyph = device.driver.contains("rtlsdr", Qt::CaseInsensitive)
            ? Art::Glyph::UsbStick : Art::Glyph::RadioBoard;
        m_icon = Art::icon(glyph, Theme::px(26), m_ink);
        setObjectName("deviceRow");
        setText(device.displayName());
        m_description = device.canReceive && device.canTransmit ? tr("RX + TX")
                         : device.canReceive ? tr("RX only") : tr("TX only");
        if (!device.serial.isEmpty())
            m_description += tr("  ·  SN %1").arg(device.serial);
        else if (!device.driver.isEmpty() && device.driver != text())
            m_description += "  ·  " + device.driver;
        setAccessibleDescription(m_description);
        setToolTip(text() + '\n' + m_description);
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        m_reveal.setDuration(190);
        m_reveal.setEasingCurve(QEasingCurve::OutCubic);
        m_reveal.setStartValue(0.);
        m_reveal.setEndValue(1.);
        connect(&m_reveal, &QVariantAnimation::valueChanged, this, [this] { update(); });
    }

    void showEvent(QShowEvent *event) override
    {
        QAbstractButton::showEvent(event);
        if (!m_reveal.currentTime())
            m_reveal.start();
    }

    QSize sizeHint() const override { return {Theme::px(200), Theme::kSpi ? 48 : 68}; }

    void paintEvent(QPaintEvent *) override
    {
        using Theme::px;
        QPainter p(this);
        if (m_reveal.state() == QAbstractAnimation::Running) {
            const qreal t = m_reveal.currentValue().toReal();
            p.setOpacity(t);
            p.translate(0, qRound(8 * (1 - t)));
        }
        if (!isEnabled())
            p.setOpacity(.55);
        const bool selected = isChecked();
        p.fillRect(rect(), Theme::panel);
        if (selected || isDown())
            p.fillRect(rect(), Theme::faded(m_ink, isDown() ? 70 : 33));
        p.setPen(selected || (hasFocus() && testAttribute(Qt::WA_KeyboardFocusChange))
                     ? m_ink : Theme::edge);
        p.drawRect(rect().adjusted(0, 0, -1, -1));
        if (selected)
            p.fillRect(0, 0, px(4), height(), m_ink);

        const int cy = height() / 2;
        p.drawPixmap(px(10), cy - m_icon.height() / 2, m_icon);
        const int left = px(45);
        const int room = width() - left - px(41);
        const auto line = [&](int y, QFont font, QColor ink, const QString &value) {
            p.setFont(font);
            p.setPen(ink);
            p.drawText(left, y, room, px(20), Qt::AlignVCenter,
                       p.fontMetrics().elidedText(value, Qt::ElideMiddle, room));
        };
        line(cy - px(20), Theme::display(px(14)), selected ? m_ink : Theme::paper, text());
        line(cy, Theme::mono(px(11)), selected ? Theme::paper : Theme::muted, m_description);

        p.setRenderHint(QPainter::Antialiasing);
        const QPoint center(width() - px(21), cy);
        p.setBrush(selected ? m_ink : Theme::scope);
        p.setPen(QPen(selected ? m_ink : Theme::muted, 1.5));
        p.drawEllipse(center, px(10), px(10));
        if (selected) {
            p.setPen(QPen(Theme::base, px(2), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.translate(center);
            p.drawPolyline(QPolygon{{-px(5), 0}, {-px(1), px(4)}, {px(5), -px(4)}});
        }
    }

private:
    QVariantAnimation m_reveal;
    QColor m_ink;
    QPixmap m_icon;
    QString m_description;
};
} // namespace

DeviceSection::DeviceSection(Role role, QWidget *parent)
    : QWidget(parent), m_role(role),
      m_key(role == Role::Receiver ? QStringLiteral("devices/rx") : QStringLiteral("devices/tx")),
      m_group(new QButtonGroup(this)), m_clear(new QPushButton(tr("CLEAR"), this)),
      m_empty(new QLabel(this)), m_list(new QVBoxLayout)
{
    const bool rx = role == Role::Receiver;
    setObjectName(rx ? "receivers" : "transmitters");
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(4);
    auto *header = new QHBoxLayout;
    auto *title = new QLabel(rx ? tr("RX   /   RECEIVER") : tr("TX   /   TRANSMITTER"), this);
    Theme::setRole(title, rx ? "rx" : "tx");
    header->addWidget(title, 1);
    m_clear->setObjectName("deviceClear");
    m_clear->setAccessibleName(rx ? tr("Clear receiver") : tr("Clear transmitter"));
    m_clear->setCursor(Qt::PointingHandCursor);
    header->addWidget(m_clear);
    root->addLayout(header);
    m_empty->setText(rx ? tr("No receiver available") : tr("No transmitter available"));
    Theme::setRole(m_empty, "muted");
    root->addWidget(m_empty);
    m_list->setSpacing(4);
    root->addLayout(m_list);

    connect(m_group, &QButtonGroup::idClicked, this, &DeviceSection::saveSelection);
    connect(m_clear, &QPushButton::clicked, this, [this] {
        if (auto *button = m_group->checkedButton()) {
            m_group->setExclusive(false);
            button->setChecked(false);
            m_group->setExclusive(true);
            saveSelection();
        }
    });
}

void DeviceSection::setDevices(const QVector<DeviceInfo> &devices)
{
    while (auto *item = m_list->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    m_devices.clear();
    const QSettings prefs;
    const auto name = prefs.value(m_key).toString();
    const auto serial = prefs.value(m_key + "Serial").toString();
    const bool rx = m_role == Role::Receiver;
    for (const auto &device : devices) {
        if (!(rx ? device.canReceive : device.canTransmit))
            continue;
        auto *row = new RadioRow(device, rx ? Theme::rx : Theme::tx, this);
        m_group->addButton(row, m_devices.size());
        m_devices.append(device);
        m_list->addWidget(row);
        if (!name.isEmpty() && !m_group->checkedButton() && preferenceName(device) == name
            && (serial.isEmpty() || serial == device.serial))
            row->setChecked(true);
    }
    m_empty->setVisible(m_devices.isEmpty());
    m_clear->setEnabled(m_group->checkedButton() != nullptr);
}

std::optional<DeviceInfo> DeviceSection::selected() const
{
    const int id = m_group->checkedId();
    if (id < 0 || id >= m_devices.size())
        return std::nullopt;
    return m_devices[id];
}

void DeviceSection::saveSelection()
{
    const auto device = selected();
    m_clear->setEnabled(device.has_value());
    QSettings prefs;
    prefs.setValue(m_key, device ? preferenceName(*device) : QString());
    prefs.setValue(m_key + "Serial", device ? device->serial : QString());
    emit selectionChanged();
}

} // namespace duality
