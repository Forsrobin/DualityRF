#include "dsp/RxConditioner.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace duality {

std::optional<StreamParams> receiverTuning(const StreamParams &requested,
                                           RxCorrections corrections,
                                           Range frequencyRange)
{
    if (!std::isfinite(requested.frequencyHz) || requested.frequencyHz <= 0 ||
        !std::isfinite(requested.sampleRateHz) || requested.sampleRateHz <= 0)
        return std::nullopt;
    if (!corrections.offsetTuning)
        return requested;

    const double offset = requested.sampleRateHz / 16;
    const bool known = frequencyRange.max > frequencyRange.min;
    if (known && !frequencyRange.contains(requested.frequencyHz))
        return std::nullopt;
    StreamParams hw = requested;
    hw.frequencyHz += offset;
    if (known && !frequencyRange.contains(hw.frequencyHz)) {
        hw.frequencyHz = requested.frequencyHz - offset;
        if (hw.frequencyHz <= 0 || !frequencyRange.contains(hw.frequencyHz))
            return std::nullopt;
    }
    // Keep the wanted channel inside a manually selected analogue filter.
    if (hw.bandwidthHz > 0 && hw.bandwidthHz < hw.sampleRateHz)
        hw.bandwidthHz = std::min(hw.sampleRateHz, hw.bandwidthHz + 2 * offset);
    return hw;
}

RxConditioner::RxConditioner(const StreamParams &requested, RxCorrections corrections,
                             const StreamParams &hardware)
    : m_corrections(corrections)
    , m_alpha(-std::expm1(-2 * std::numbers::pi * 15.0 / requested.sampleRateHz))
    , m_warmup(0)
    , m_interval(std::max(1LL, std::llround(requested.sampleRateHz * 0.020)))
{
    if (!corrections.offsetTuning)
        return;
    // An RF tone at the requested centre arrives at -offset. Rotate it
    // back to zero with a periodic oscillator that cannot drift over time.
    const double direction = hardware.frequencyHz > requested.frequencyHz ? 1 : -1;
    for (std::size_t i = 0; i < m_rotation.size(); ++i)
        m_rotation[i] = std::polar(1.0f, static_cast<float>(
            direction * 2 * std::numbers::pi * i / m_rotation.size()));

    // After translation the outer 1/16 of the sampled band wraps around.
    // A unity-gain Hamming FIR rolls off before that edge (7/16 of Fs).
    constexpr double pi = std::numbers::pi;
    constexpr int mid = kTaps / 2;
    double sum = 0;
    for (int j = -mid; j <= mid; ++j) {
        const double sinc = j == 0 ? 0.75 : std::sin(0.75 * pi * j) / (pi * j);
        m_taps[mid + j] = sinc * (0.54 + 0.46 * std::cos(pi * j / mid));
        sum += m_taps[mid + j];
    }
    for (auto &tap : m_taps)
        tap /= sum;
}

void RxConditioner::process(std::span<Complex> samples)
{
    if (m_corrections.removeDc) {
        // Start with a running mean to avoid an initial DC burst. Transition
        // to a 15 Hz single-pole tracker, independent of USB block boundaries.
        for (auto &x : samples) {
            double alpha = m_alpha;
            if (m_warmup * m_alpha < 1)
                alpha = 1.0 / ++m_warmup;
            const auto v = static_cast<std::complex<double>>(x);
            m_dc += alpha * (v - m_dc);
            x = static_cast<Complex>(v - m_dc);
        }
    }

    if (m_corrections.balanceIq) {
        for (auto &x : samples) {
            const double i = x.real(), q = x.imag();
            m_i += i;
            m_q += q;
            m_ii += i * i;
            m_qq += q * q;
            m_iq += i * q;
            x.imag((x.imag() - m_leak * x.real()) * m_gain);
            if (++m_count == m_interval)
                updateBalance();
        }
    }
    if (m_corrections.offsetTuning)
        shift(samples);
}

void RxConditioner::updateBalance()
{
    // Remove the I projection from Q and match the remaining RMS to I.
    // Centre the statistics even if the DC filter is switched off. Freeze on
    // silence or strongly one-dimensional signals, which cannot calibrate IQ.
    const double ii = (m_ii - m_i * m_i / m_count) / m_count;
    const double qq = (m_qq - m_q * m_q / m_count) / m_count;
    const double iq = (m_iq - m_i * m_q / m_count) / m_count;
    m_i = m_q = m_ii = m_qq = m_iq = 0;
    m_count = 0;
    if (ii < 1e-12 || qq < 1e-12)
        return;
    const double leak = iq / ii;
    const double residual = qq - leak * iq;
    if (std::abs(leak) > 0.35 || residual < 0.5 * ii || residual > 2 * ii)
        return;
    m_leak += 0.2 * (leak - m_leak);
    m_gain += 0.2 * (std::sqrt(ii / residual) - m_gain);
}

void RxConditioner::shift(std::span<Complex> samples)
{
    for (auto &x : samples) {
        // Duplicate the ring so each FIR dot product is contiguous.
        const Complex mixed = x * m_rotation[m_phase];
        m_phase = (m_phase + 1) % m_rotation.size();
        m_history[m_pos] = m_history[m_pos + kTaps] = mixed;
        m_pos = (m_pos + 1) % kTaps;
        const Complex *window = m_history.data() + m_pos;
        Complex sum{};
        for (int j = 0; j < kTaps; ++j)
            sum += window[j] * m_taps[j];
        x = sum;
    }
}

} // namespace duality
