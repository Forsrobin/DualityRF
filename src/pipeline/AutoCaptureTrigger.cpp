#include "pipeline/AutoCaptureTrigger.h"

#include <algorithm>

namespace duality {

void AutoCaptureTrigger::configure(CapturePipeline::Plan &plan, double thresholdDb,
                                   double hangTimeMs)
{
    m_center = plan.params.frequencyHz;
    m_rate = plan.params.sampleRateHz;
    m_halfWidth = plan.captureRangeHz;
    m_threshold = static_cast<float>(thresholdDb);
    m_hang = std::chrono::milliseconds(static_cast<qint64>(hangTimeMs));
    m_detector.setAxis(m_center, m_rate);
    plan.trigger = QStringLiteral("auto");
    plan.preRollSamples = static_cast<qint64>(m_rate * 0.100);
    plan.minSegmentSamples = static_cast<qint64>(m_rate * 0.150);
    rearm();
}

AutoCaptureTrigger::Action AutoCaptureTrigger::update(const QVector<float> &row,
                                                       Clock::time_point now)
{
    if (m_phase == Phase::Finalizing)
        return Action::None;
    const bool waiting = m_phase == Phase::Listening;
    // Keep an active signal open 6 dB below the initial threshold.
    if (m_detector.signalPresent(row, m_center, m_halfWidth,
                                 waiting ? m_threshold : m_threshold - 6.f)) {
        m_lastSignal = now;
        m_phase = Phase::Recording;
        return waiting ? Action::Begin : Action::None;
    }
    if (waiting || now - m_lastSignal < m_hang)
        return Action::None;

    // Retain at most 100 ms of the quiet tail used to bridge modulation gaps.
    using namespace std::chrono;
    const auto silence = duration_cast<milliseconds>(now - m_lastSignal);
    m_drop = static_cast<qint64>(m_rate * (silence - std::min(silence, 100ms)).count() / 1000.);
    m_phase = Phase::Finalizing;
    return Action::End;
}

} // namespace duality
