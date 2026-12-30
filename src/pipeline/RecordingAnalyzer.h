#pragma once

#include "dsp/Measurements.h"
#include "storage/Session.h"

#include <QObject>
#include <QThreadPool>
#include <atomic>

namespace duality {

struct RecordingAnalysis {
    RecordingMetadata meta;
    SpectrumStats stats;
    QVector<float> spectrumDb;
    bool valid() const { return !spectrumDb.isEmpty(); }
};

// One serial queue for offline processing and fft.cache access. Workers take
// snapshots of the paths and metadata, never a pointer into a UI-owned session.
class RecordingAnalyzer : public QObject {
    Q_OBJECT
public:
    RecordingAnalyzer();
    ~RecordingAnalyzer() override;
    void cacheRecording(Session &session, const RecordingMetadata &meta);
    void compare(Session &session, int indexA, int indexB);
    void cancelComparison();
    void requestWaveform(const Session &session, int row);
    void cancelWaveforms();

signals:
    void comparisonReady(const RecordingAnalysis &a, const RecordingAnalysis &b,
                         const QVector<QVector<float>> &waterfall);
    void waveformReady(int row, const QVector<float> &peaks);

private:
    std::atomic<quint64> m_request{0};
    std::atomic<quint64> m_waveformRequest{0};
    QThreadPool m_pool;
};

} // namespace duality
