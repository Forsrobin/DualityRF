#pragma once

#include "dsp/PeakDetector.h"
#include "pipeline/CapturePipeline.h"

#include <chrono>

namespace duality {

// One detector for continuous Capture/FOB runs and single Remote keys. Feed
// unaveraged frames from SpectrumProcessor on the UI thread.
class AutoCaptureTrigger {
public:
    using Clock = std::chrono::steady_clock;
    enum class Action { None, Begin, End };

    void configure(CapturePipeline::Plan &plan, double thresholdDb, double hangTimeMs);
    void rearm() { m_phase = Phase::Listening; }
    Action update(const QVector<float> &row, Clock::time_point now = Clock::now());
    qint64 trailingSamples() const { return m_drop; }

private:
    enum class Phase { Listening, Recording, Finalizing };
    Phase m_phase = Phase::Listening;
    PeakDetector m_detector;
    double m_center = 0, m_halfWidth = 0, m_rate = 0;
    float m_threshold = 0;
    std::chrono::milliseconds m_hang{};
    Clock::time_point m_lastSignal;
    qint64 m_drop = 0;
};

} // namespace duality
