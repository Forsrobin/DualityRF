#pragma once

#include "core/Types.h"
#include "dsp/PeakDetector.h"

#include <chrono>
#include <optional>

namespace duality {

// One pass of the Identifier. The live readout, burst envelope and final
// centroid all refer to the same unaveraged, FFT-shifted input.
class IdentifierScan {
public:
    using Clock = std::chrono::steady_clock;
    enum class State { Idle, Searching, Collecting, Locked };

    void start(const StreamParams &params, float thresholdDb);
    void reset();
    void stop();
    void observe(const QVector<float> &row, Clock::time_point now = Clock::now());

    State state() const { return m_state; }
    const QVector<float> &trace() const { return m_trace; }
    const QVector<float> &envelope() const { return m_envelope; }
    const std::optional<DetectedPeak> &peak() const { return m_peak; }

private:
    StreamParams m_params;
    float m_threshold = -20.f;
    State m_state = State::Idle;
    QVector<float> m_trace;
    QVector<float> m_envelope;
    std::optional<DetectedPeak> m_peak;
    Clock::time_point m_onset, m_lastSignal;
};

} // namespace duality
