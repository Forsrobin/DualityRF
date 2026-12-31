#include "dsp/IdentifierScan.h"
#include "dsp/SpectrumAccumulator.h"

#include <algorithm>
#include <cmath>

namespace duality {

void IdentifierScan::start(const StreamParams &params, float thresholdDb)
{
    m_params = params;
    m_threshold = thresholdDb;
    reset();
}

void IdentifierScan::reset()
{
    m_trace.clear();
    m_envelope.clear();
    m_peak.reset();
    m_state = State::Searching;
}

void IdentifierScan::stop()
{
    reset();
    m_state = State::Idle;
}

void IdentifierScan::observe(const QVector<float> &row, Clock::time_point now)
{
    using namespace std::chrono_literals;
    if (m_state == State::Idle || m_state == State::Locked || row.size() < 2)
        return;

    const auto strongest = std::max_element(row.cbegin(), row.cend());
    if (!std::isfinite(*strongest))
        return;
    if (m_trace.size() != row.size())
        reset();
    m_trace = row;
    // Digital silence is a flat line at the FFT floor. Its first bin is
    // not a carrier. During a burst it still counts towards the quiet time.
    if (m_state == State::Searching && *strongest <= powerToDb(0.)) {
        m_peak.reset();
        return;
    }

    // FFT shift puts DC at N/2. The last bin is one bin short of the high edge.
    const double binHz = m_params.sampleRateHz / row.size();
    const double lowHz = m_params.frequencyHz - (row.size() / 2) * binHz;
    const double peakHz = lowHz + (strongest - row.cbegin()) * binHz;
    if (m_state == State::Searching || !m_peak || *strongest > m_peak->powerDb)
        m_peak = DetectedPeak{peakHz, *strongest};

    if (*strongest > m_threshold) {
        if (m_state == State::Searching) {
            m_onset = now;
            m_state = State::Collecting;
            m_envelope = row;
        } else {
            for (qsizetype i = 0; i < row.size(); ++i)
                m_envelope[i] = std::max(m_envelope[i], row[i]);
        }
        m_lastSignal = now;
    }

    // Bridge short packet gaps and resolve continuous carriers after 3 s.
    if (m_state != State::Collecting ||
        (now - m_lastSignal < 200ms && now - m_onset < 3s))
        return;

    // PeakDetector maps the first and last samples to the axis endpoints.
    const double coveredHz = (row.size() - 1) * binHz;
    PeakDetector detector;
    detector.setAxis(lowHz + coveredHz / 2, coveredHz);
    detector.setThresholdDb(m_threshold);
    const auto peaks = detector.update(m_envelope);
    if (peaks.isEmpty()) {
        reset();
        return;
    }
    m_peak = peaks.front();
    m_trace = m_envelope;
    m_state = State::Locked;
}

} // namespace duality
