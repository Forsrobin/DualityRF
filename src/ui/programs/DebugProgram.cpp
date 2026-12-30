#include "ui/programs/DebugProgram.h"

#include "ui/Theme.h"
#include "ui/panels/VizPanel.h"
#include "ui/widgets/SpectrumWidget.h"
#include "ui/widgets/WaterfallWidget.h"

#include <QComboBox>
#include <QDir>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QScroller>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>

#include <cmath>

namespace duality {

namespace {

QString formatHz(double hz)
{
    if (std::abs(hz) >= 1e6)
        return QStringLiteral("%1 MHz").arg(hz / 1e6, 0, 'f', 3);
    if (std::abs(hz) >= 1e3)
        return QStringLiteral("%1 kHz").arg(hz / 1e3, 0, 'f', 1);
    return QStringLiteral("%1 Hz").arg(hz, 0, 'f', 0);
}

} // namespace

DebugProgram::DebugProgram(SessionStore *store, RecordingAnalyzer *analyzer, QWidget *parent)
    : QWidget(parent)
    , m_store(store)
    , m_analyzer(analyzer)
    , m_sessionCombo(new QComboBox(this))
    , m_recordingA(new QComboBox(this))
    , m_recordingB(new QComboBox(this))
    , m_replayA(new QPushButton(tr("REPLAY A"), this))
    , m_replayB(new QPushButton(tr("REPLAY B"), this))
    , m_spectrum(new SpectrumWidget(this))
    , m_waterfall(new WaterfallWidget(this))
    , m_table(new QTableWidget(this))
{
    auto *top = new QGridLayout;
    top->addWidget(new QLabel(tr("Session"), this), 0, 0);
    top->addWidget(m_sessionCombo, 0, 1, 1, 3);
    top->setColumnStretch(1, 1);
    auto *picks = new QHBoxLayout;
    picks->addWidget(new QLabel(tr("A"), this));
    picks->addWidget(m_recordingA, 1);
    picks->addWidget(new QLabel(tr("B"), this));
    picks->addWidget(m_recordingB, 1);
    top->addLayout(picks, 1, 0, 1, 4);
    for (auto *combo : {m_sessionCombo, m_recordingA, m_recordingB}) {
        combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        combo->setPlaceholderText(tr("None"));
    }

    m_table->setColumnCount(3);
    m_table->setHorizontalHeaderLabels({tr("Property"), tr("A"), tr("B")});
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setAlternatingRowColors(true);
    m_table->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    QScroller::grabGesture(m_table->viewport(), QScroller::TouchGesture);
    m_table->verticalHeader()->setVisible(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto *buttons = new QHBoxLayout;
    buttons->addWidget(m_replayA);
    buttons->addWidget(m_replayB);

    // Session and recording selectors, metadata table and replay buttons.
    auto *controls = new QWidget(this);
    auto *controlsLayout = new QVBoxLayout(controls);
    controlsLayout->setContentsMargins(0, 0, 0, 0);
    controlsLayout->addLayout(top);
    controlsLayout->addWidget(m_table, 1);
    controlsLayout->addLayout(buttons);

    // The lower third switches between the offline waterfall and FFT.
    m_spectrum->setMinimumHeight(60);
    m_waterfall->setMinimumHeight(60);
    auto *viz = new VizPanel(m_waterfall, m_spectrum, this);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(5, 5, 5, 0);
    layout->addWidget(controls, 2);
    layout->addWidget(viz, 1);

    connect(m_analyzer, &RecordingAnalyzer::comparisonReady, this, &DebugProgram::showComparison);
    connect(m_sessionCombo, &QComboBox::currentIndexChanged, this,
            &DebugProgram::onSessionChanged);
    connect(m_recordingA, &QComboBox::currentIndexChanged, this,
            &DebugProgram::onRecordingChanged);
    connect(m_recordingB, &QComboBox::currentIndexChanged, this,
            &DebugProgram::onRecordingChanged);
    connect(m_replayA, &QPushButton::clicked, this, [this] {
        const int idx = m_recordingA->currentIndex();
        if (m_session && idx >= 0 && idx < m_session->recordings().size()) {
            const RecordingMetadata &m = m_session->recordings()[idx];
            emit replayRequested(m_session->recordingPath(m), m);
        }
    });
    connect(m_replayB, &QPushButton::clicked, this, [this] {
        const int idx = m_recordingB->currentIndex();
        if (m_session && idx >= 0 && idx < m_session->recordings().size()) {
            const RecordingMetadata &m = m_session->recordings()[idx];
            emit replayRequested(m_session->recordingPath(m), m);
        }
    });
}

void DebugProgram::refreshSessions()
{
    const QString previous = m_sessionCombo->currentText();
    QSignalBlocker block(m_sessionCombo);
    m_sessionCombo->clear();
    for (const QString &dir : m_store->listSessionDirs())
        m_sessionCombo->addItem(QDir(dir).dirName().remove(QStringLiteral("Session_")), dir);

    const int idx = m_sessionCombo->findText(previous);
    m_sessionCombo->setCurrentIndex(idx >= 0 ? idx : 0);
    onSessionChanged(m_sessionCombo->currentIndex());
}

void DebugProgram::onSessionChanged(int index)
{
    QSignalBlocker blockA(m_recordingA), blockB(m_recordingB);
    m_session.reset();
    m_recordingA->clear();
    m_recordingB->clear();
    if (index < 0) {
        updateViews();
        return;
    }
    m_session = Session::load(m_sessionCombo->itemData(index).toString());
    if (!m_session) {
        updateViews();
        return;
    }
    for (const RecordingMetadata &m : m_session->recordings()) {
        const auto label = m.file.startsWith(QStringLiteral("recording_")) ? m.file.mid(10) : m.file;
        m_recordingA->addItem(label);
        m_recordingB->addItem(label);
    }
    if (m_recordingA->count() > 0) {
        m_recordingA->setCurrentIndex(0);
        m_recordingB->setCurrentIndex(m_recordingB->count() > 1 ? 1 : 0);
    }
    updateViews();
}

void DebugProgram::onRecordingChanged()
{
    updateViews();
}

void DebugProgram::updateViews()
{
    m_analyzer->cancelComparison();
    m_spectrum->clear();
    m_spectrum->setAxis(0, 0);
    m_waterfall->clear();
    m_replayA->setEnabled(false);
    m_replayB->setEnabled(false);
    fillTable({}, {});
    if (m_session && m_recordingA->currentIndex() >= 0 && m_recordingB->currentIndex() >= 0) {
        m_table->item(0, 1)->setText(tr("Loading…"));
        m_table->item(0, 2)->setText(tr("Loading…"));
        m_analyzer->compare(*m_session, m_recordingA->currentIndex(), m_recordingB->currentIndex());
    }
}

void DebugProgram::showComparison(const RecordingAnalysis &a, const RecordingAnalysis &b,
                                  const QVector<QVector<float>> &rows)
{
    const auto &axis = a.valid() ? a : b;
    m_spectrum->setAxis(axis.meta.frequencyHz, axis.meta.sampleRateHz);
    m_spectrum->setTrace(a.spectrumDb);
    if (b.meta.file != a.meta.file)
        m_spectrum->setSecondaryTrace(b.spectrumDb);
    m_waterfall->setRows(rows);
    m_replayA->setEnabled(a.valid());
    m_replayB->setEnabled(b.valid());
    fillTable(a, b);
}

void DebugProgram::fillTable(const RecordingAnalysis &a, const RecordingAnalysis &b)
{
    const auto describe = [](const RecordingAnalysis &x) -> QStringList {
        if (!x.valid())
            return QStringList{"", "", "", "", "", "", "", "", "", "", ""};
        return QStringList{
            formatHz(x.meta.frequencyHz),
            QStringLiteral("%1 MS/s").arg(x.meta.sampleRateHz / 1e6, 0, 'f', 3),
            x.meta.bandwidthHz > 0 ? formatHz(x.meta.bandwidthHz)
                                   : QStringLiteral("auto"),
            QStringLiteral("%1 s").arg(x.meta.durationSec, 0, 'f', 2),
            QString::number(x.meta.samples),
            x.meta.startedUtc.toString(Qt::ISODate),
            QStringLiteral("%1 (%2)").arg(x.meta.deviceLabel,
                                          x.meta.deviceSerial),
            formatHz(x.stats.occupiedBandwidthHz),
            QStringLiteral("%1 dBFS").arg(x.stats.meanDb, 0, 'f', 1),
            QStringLiteral("%1 dBFS").arg(x.stats.peakDb, 0, 'f', 1),
            formatHz(x.stats.peakOffsetHz),
        };
    };
    const QStringList names{
        tr("Frequency"),       tr("Sample rate"),   tr("Bandwidth"),
        tr("Duration"),        tr("Samples"),       tr("Started (UTC)"),
        tr("Device"),          tr("Occupied BW (99%)"), tr("Mean power"),
        tr("Peak power"),      tr("Peak offset"),
    };
    const QStringList va = describe(a);
    const QStringList vb = describe(b);

    m_table->setRowCount(names.size());
    for (int i = 0; i < names.size(); ++i) {
        m_table->setItem(i, 0, new QTableWidgetItem(names[i]));
        m_table->setItem(i, 1, new QTableWidgetItem(va[i]));
        m_table->setItem(i, 2, new QTableWidgetItem(vb[i]));
        m_table->item(i, 1)->setForeground(Theme::rx);
        m_table->item(i, 2)->setForeground(Theme::accent);
    }
    m_table->resizeRowsToContents();
}

} // namespace duality
