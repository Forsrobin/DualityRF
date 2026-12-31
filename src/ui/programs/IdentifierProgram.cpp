#include "ui/programs/IdentifierProgram.h"

#include "ui/Theme.h"
#include "ui/widgets/IdentifierScope.h"

#include <QComboBox>
#include <QFormLayout>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace duality {

namespace {
struct Band {
    const char *name;
    double frequencyMHz;
    double sampleRateMSps;
};

constexpr Band kBands[] = {
    {"315 MHz (ISM)", 315., 2.},
    {"433.92 MHz (ISM)", 433.92, 2.},
    {"868 MHz (ISM)", 868., 2.},
    {"915 MHz (ISM)", 915., 2.},
    {"2450 MHz (ISM)", 2450., 10.},
};
} // namespace

IdentifierProgram::IdentifierProgram(QWidget *parent)
    : QWidget(parent), m_band(new QComboBox(this)), m_threshold(new QSpinBox(this)),
      m_scope(new IdentifierScope(this)), m_setup(new QWidget(this)),
      m_start(new QPushButton(tr("START"), this)), m_reset(new QPushButton(tr("RESET"), this)),
      m_stop(new QPushButton(tr("STOP"), this))
{
    for (const Band &band : kBands)
        m_band->addItem(QString::fromUtf8(band.name));
    m_band->setCurrentIndex(1);
    m_threshold->setRange(-120, 20);
    m_threshold->setValue(-20);
    m_threshold->setSuffix(tr(" dB"));

    const int gap = Theme::px(7);
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(gap, gap, gap, gap);
    root->setSpacing(gap);
    root->addWidget(m_scope, 1);

    auto *form = new QFormLayout(m_setup);
    form->setContentsMargins(0, 0, 0, 0);
    form->setSpacing(gap);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->addRow(tr("Band"), m_band);
    form->addRow(tr("Peak level"), m_threshold);
    root->addWidget(m_setup);

    auto *actions = new QHBoxLayout;
    actions->setSpacing(gap);
    Theme::setRole(m_start, "primary");
    Theme::setRole(m_reset, "primary");
    Theme::setRole(m_stop, "stop");
    m_start->setObjectName("scanStart");
    for (auto *button : {m_start, m_reset, m_stop}) {
        button->setMinimumHeight(Theme::px(44));
        button->setCursor(Qt::PointingHandCursor);
        actions->addWidget(button, 1);
    }
    root->addLayout(actions);
    connect(m_start, &QPushButton::clicked, this, &IdentifierProgram::startRequested);
    connect(m_stop, &QPushButton::clicked, this, &IdentifierProgram::stopRequested);
    connect(m_reset, &QPushButton::clicked, this, &IdentifierProgram::resetRequested);

    const auto retune = [this] { m_scope->setTuning(streamParams(), thresholdDb()); };
    connect(m_band, &QComboBox::currentIndexChanged, this, retune);
    connect(m_threshold, &QSpinBox::valueChanged, this, retune);
    retune();
    setScan(IdentifierScan{});
}

StreamParams IdentifierProgram::streamParams() const
{
    const auto &band = kBands[m_band->currentIndex()];
    StreamParams params;
    params.frequencyHz = band.frequencyMHz * 1e6;
    params.sampleRateHz = band.sampleRateMSps * 1e6;
    params.gainDb = 30.;
    return params;
}

float IdentifierProgram::thresholdDb() const
{
    return static_cast<float>(m_threshold->value());
}

void IdentifierProgram::setScan(const IdentifierScan &scan)
{
    using State = IdentifierScan::State;
    const bool idle = scan.state() == State::Idle;
    m_setup->setVisible(idle);
    m_start->setVisible(idle);
    m_reset->setVisible(scan.state() == State::Locked);
    m_stop->setVisible(!idle);
    m_scope->setScan(scan);
}

QString IdentifierProgram::infoText()
{
    return tr("<p>Choose an RX device, a band and the peak level that should trigger a "
              "measurement. Press <b>START</b> to listen.</p>"
              "<p>Frequency increases clockwise from the lower left. The tuned frequency "
              "is at the top. Bars grow taller and brighter above the noise floor. "
              "The dashed purple arc marks the trigger. The sweep shows activity, "
              "with no directional meaning.</p>"
              "<p>Gold marks a distinct peak. A gold arc on the outer rim means the "
              "trigger was crossed. The meter below always uses the same dB scale.</p>"
              "<p><b>Searching</b> shows the strongest FFT bin, even below the trigger. "
              "Offset is measured from the tuned frequency.</p>"
              "<p><b>Tracking</b> holds the strongest peaks across the burst. After 200 ms "
              "of quiet or 3 seconds of signal, the display freezes on the power-weighted "
              "centre of the strongest group of peaks.</p>"
              "<p><b>RESET</b> scans again with the same settings. <b>STOP</b> returns to setup.</p>");
}

} // namespace duality
