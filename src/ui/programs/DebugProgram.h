#pragma once

#include "storage/SessionStore.h"
#include "pipeline/RecordingAnalyzer.h"

#include <QVector>
#include <QWidget>

#include <memory>

class QComboBox;
class QPushButton;
class QTableWidget;

namespace duality {

class SpectrumWidget;
class WaterfallWidget;

// Offline analysis view: open a session, compare two recordings (A/B) with
// overlaid average FFTs, per-recording waterfall, side-by-side metadata and
// measured signal characteristics; replay either recording.
class DebugProgram : public QWidget {
    Q_OBJECT
public:
    DebugProgram(SessionStore *store, RecordingAnalyzer *analyzer, QWidget *parent = nullptr);

    void refreshSessions();

signals:
    void replayRequested(const QString &absPath,
                         const duality::RecordingMetadata &meta);

private slots:
    void onSessionChanged(int index);
    void onRecordingChanged();

private:
    void updateViews();
    void showComparison(const RecordingAnalysis &a, const RecordingAnalysis &b,
                        const QVector<QVector<float>> &rows);
    void fillTable(const RecordingAnalysis &a, const RecordingAnalysis &b);

    SessionStore *m_store;
    RecordingAnalyzer *m_analyzer;
    std::unique_ptr<Session> m_session;

    QComboBox *m_sessionCombo;
    QComboBox *m_recordingA;
    QComboBox *m_recordingB;
    QPushButton *m_replayA;
    QPushButton *m_replayB;
    SpectrumWidget *m_spectrum;
    WaterfallWidget *m_waterfall;
    QTableWidget *m_table;
};

} // namespace duality
