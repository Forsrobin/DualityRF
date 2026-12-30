#include "ui/panels/CapturePanel.h"
#include "ui/Theme.h"

#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSettings>

namespace duality {

namespace {

// Settings persisted across restarts, like the device selection.
const auto kFrequencyKey = QStringLiteral("capture/frequencyMHz");
const auto kPeakThresholdKey = QStringLiteral("capture/peakThresholdDb");
const auto kCaptureRangeKey = QStringLiteral("capture/rangeKHz");
const auto kHangTimeKey = QStringLiteral("capture/hangTimeMs");

} // namespace

CapturePanel::CapturePanel(QWidget *parent)
    : QWidget(parent)
    , m_frequency(new QDoubleSpinBox(this))
    , m_sampleRate(new QDoubleSpinBox(this))
    , m_gain(new QDoubleSpinBox(this))
    , m_peakThreshold(new QDoubleSpinBox(this))
    , m_captureRange(new QDoubleSpinBox(this))
    , m_hangTime(new QDoubleSpinBox(this))
    , m_replayMode(new QCheckBox(tr("Replay mode"), this))
    , m_disableTxAfterCapture(new QCheckBox(tr("Disable TX after capture"), this))
    , m_txIndicator(new QLabel(tr("TX"), this))
    , m_monitorButton(new QPushButton(tr("MONITOR"), this))
    , m_recordButton(new QPushButton(tr("RECORD"), this))
    , m_stopButton(new QPushButton(tr("STOP"), this))
{
    m_frequency->setRange(0.1, 7500.0);
    m_frequency->setDecimals(3);
    m_frequency->setValue(433.10);
    m_frequency->setSuffix(tr(" MHz"));

    m_sampleRate->setRange(0.1, 61.44);
    m_sampleRate->setDecimals(3);
    m_sampleRate->setValue(2.0);
    m_sampleRate->setSuffix(tr(" MS/s"));

    m_gain->setRange(0.0, 76.0);
    m_gain->setDecimals(1);
    m_gain->setValue(32.0);
    m_gain->setSuffix(tr(" dB"));

    m_peakThreshold->setRange(-110.0, 0.0);
    m_peakThreshold->setDecimals(1);
    m_peakThreshold->setSingleStep(5.0);
    m_peakThreshold->setValue(-25.0);
    m_peakThreshold->setSuffix(tr(" dB"));

    m_captureRange->setRange(1.0, 5000.0);
    m_captureRange->setDecimals(1);
    m_captureRange->setSingleStep(10.0);
    m_captureRange->setValue(40.0);
    m_captureRange->setPrefix(tr("± "));
    m_captureRange->setSuffix(tr(" kHz"));

    m_hangTime->setRange(50.0, 5000.0);
    m_hangTime->setDecimals(0);
    m_hangTime->setSingleStep(50.0);
    m_hangTime->setValue(kDefaultHangMs);
    m_hangTime->setSuffix(tr(" ms"));

    Theme::setRole(m_replayMode, "warning");
    Theme::setRole(m_recordButton, "primary");
    Theme::setRole(m_stopButton, "stop");
    Theme::setRole(m_txIndicator, "lamp");

    // On by default: the concurrent TX is dropped once the second segment is
    // captured (only takes effect while replay mode is armed).
    m_disableTxAfterCapture->setChecked(true);

    // Small "TX" lamp reflecting the concurrent-TX enable state; lit when on.
    m_txIndicator->setAlignment(Qt::AlignCenter);
    setConcurrentTxEnabled(false);

    // Concurrent-TX status lamp sits beside its label, left-aligned so the tiny
    // lamp does not stretch across the row.
    auto *txRow = new QHBoxLayout;
    txRow->addWidget(m_txIndicator);
    txRow->addStretch(1);

    auto *layout = new QFormLayout(this);
    layout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    // The arming buttons up top so they stay in view without scrolling the form.
    auto *actions = new QHBoxLayout;
    actions->addWidget(m_monitorButton);
    actions->addWidget(m_recordButton);
    actions->addWidget(m_stopButton);
    layout->addRow(actions);
    layout->addRow(tr("Concurrent TX"), txRow);
    layout->addRow(m_replayMode);
    layout->addRow(m_disableTxAfterCapture);
    auto *settingsLabel = new QLabel(tr("TUNING"), this);
    Theme::setRole(settingsLabel, "section");
    layout->addRow(settingsLabel);
    layout->addRow(tr("Frequency"), m_frequency);
    layout->addRow(tr("Sample rate"), m_sampleRate);
    layout->addRow(tr("RX gain"), m_gain);
    layout->addRow(tr("Peak level"), m_peakThreshold);
    layout->addRow(tr("Capture range"), m_captureRange);
    layout->addRow(tr("Hang time"), m_hangTime);

    connect(m_monitorButton, &QPushButton::clicked, this,
            &CapturePanel::monitorRequested);
    connect(m_recordButton, &QPushButton::clicked, this,
            &CapturePanel::recordRequested);
    connect(m_stopButton, &QPushButton::clicked, this,
            &CapturePanel::stopRequested);
    for (QDoubleSpinBox *box : {m_frequency, m_sampleRate, m_captureRange})
        connect(box, &QDoubleSpinBox::valueChanged, this,
                &CapturePanel::paramsChanged);
    connect(m_peakThreshold, &QDoubleSpinBox::valueChanged, this,
            &CapturePanel::peakThresholdChanged);

    // Restore the last used values, then persist every edit.
    QSettings settings;
    m_frequency->setValue(
        settings.value(kFrequencyKey, m_frequency->value()).toDouble());
    m_peakThreshold->setValue(
        settings.value(kPeakThresholdKey, m_peakThreshold->value())
            .toDouble());
    m_captureRange->setValue(
        settings.value(kCaptureRangeKey, m_captureRange->value()).toDouble());
    m_hangTime->setValue(
        settings.value(kHangTimeKey, m_hangTime->value()).toDouble());
    const auto persist = [this](QDoubleSpinBox *box, const QString &key) {
        connect(box, &QDoubleSpinBox::valueChanged, this,
                [key](double value) { QSettings().setValue(key, value); });
    };
    persist(m_frequency, kFrequencyKey);
    persist(m_peakThreshold, kPeakThresholdKey);
    persist(m_captureRange, kCaptureRangeKey);
    persist(m_hangTime, kHangTimeKey);

    setRunning(false);
}

StreamParams CapturePanel::streamParams() const
{
    StreamParams p;
    p.frequencyHz = m_frequency->value() * 1e6;
    p.sampleRateHz = m_sampleRate->value() * 1e6;
    p.bandwidthHz = 0.0; // auto: let the SDR pick a bandwidth for the rate
    p.gainDb = m_gain->value();
    return p;
}

QString CapturePanel::trigger() const
{
    // The FOB only runs the auto trigger.
    return QStringLiteral("auto");
}

double CapturePanel::peakThresholdDb() const
{
    return m_peakThreshold->value();
}

double CapturePanel::captureRangeHz() const
{
    return m_captureRange->value() * 1e3;
}

double CapturePanel::hangTimeMs() const
{
    return m_hangTime->value();
}

bool CapturePanel::replayMode() const
{
    return m_replayMode->isChecked();
}

bool CapturePanel::disableTxAfterCapture() const
{
    return m_disableTxAfterCapture->isChecked();
}

void CapturePanel::setRunning(bool running)
{
    m_monitorButton->setEnabled(!running);
    m_recordButton->setEnabled(!running);
    m_stopButton->setEnabled(running);
}

void CapturePanel::setConcurrentTxEnabled(bool enabled)
{
    m_txIndicator->setEnabled(enabled);
    m_txIndicator->setToolTip(enabled ? tr("Concurrent TX enabled")
                                      : tr("Concurrent TX disabled"));
}

} // namespace duality
