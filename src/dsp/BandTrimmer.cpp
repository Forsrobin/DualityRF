#include "dsp/BandTrimmer.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace duality {

namespace {

// Approximate main-lobe width (in normalized frequency) of a Hamming window,
// used to size the filter for a target transition band.
constexpr double kHammingTransition = 3.3;

} // namespace

BandTrimmer::BandTrimmer(double inputRateHz, double halfWidthHz)
    : m_inputRateHz(inputRateHz)
    , m_bandwidthHz(2.0 * halfWidthHz)
{
    // Nothing sensible to trim: no band set, or the band already spans (almost)
    // the whole capture. Leave the samples as-is.
    if (halfWidthHz <= 0.0 || inputRateHz <= 0.0 ||
        m_bandwidthHz >= inputRateHz * 0.95)
        return;

    // Keep the capture sample rate (m_decimation stays 1) so the trimmed file
    // is still replayable by the transmit hardware, which cannot stream at the
    // low rates a decimated band would need. Just band-limit the content to
    // ±halfWidthHz with a low-pass whose transition sits above the passband
    // edge, so everything outside the capture range is removed.
    const double transitionHz =
        std::max(0.3 * halfWidthHz, 0.002 * inputRateHz);
    double fc = (halfWidthHz + 0.5 * transitionHz) / inputRateHz;
    fc = std::min(fc, 0.49); // stay below Nyquist
    int taps = static_cast<int>(
        std::ceil(kHammingTransition * inputRateHz / transitionHz));
    taps = std::clamp(taps, 31, 1023);
    if (taps % 2 == 0)
        ++taps;

    m_taps.resize(taps);
    const int half = (taps - 1) / 2;
    const double twoPi = 2.0 * std::numbers::pi;
    double sum = 0.0;
    for (int n = 0; n < taps; ++n) {
        const int k = n - half;
        const double sinc =
            (k == 0) ? 2.0 * fc
                     : std::sin(twoPi * fc * k) / (std::numbers::pi * k);
        const double hamming =
            0.54 - 0.46 * std::cos(twoPi * n / (taps - 1));
        const double h = sinc * hamming;
        m_taps[n] = static_cast<float>(h);
        sum += h;
    }
    // Normalize to unity DC gain so signal levels are preserved.
    if (sum != 0.0)
        for (float &h : m_taps)
            h = static_cast<float>(h / sum);
}

std::vector<Complex> BandTrimmer::process(std::span<const Complex> in) const
{
    if (m_taps.empty())
        return std::vector<Complex>(in.begin(), in.end());

    const int taps = static_cast<int>(m_taps.size());
    const int half = (taps - 1) / 2;
    const int n = static_cast<int>(in.size());
    const int outN = n / m_decimation;

    std::vector<Complex> out;
    out.reserve(std::max(0, outN));
    for (int k = 0; k < outN; ++k) {
        const int center = k * m_decimation;
        Complex acc{0.0f, 0.0f};
        for (int j = 0; j < taps; ++j) {
            const int idx = center + j - half;
            if (idx >= 0 && idx < n)
                acc += m_taps[j] * in[idx];
        }
        out.push_back(acc);
    }
    return out;
}

void BandTrimmer::resetStream()
{
    if (passthrough())
        return;

    const std::size_t half = m_taps.size() / 2;
    m_hist.assign(half, Complex{}); // zero extension at the left edge
    if (m_forward)
        return;

    // Centre the symmetric FIR at bin zero so its frequency response is
    // real. Fold FFTW's inverse scaling into the once-per-filter setup.
    constexpr int n = 4096; // at most 1023 taps, at least 3074 valid outputs
    m_forward = std::make_unique<FftEngine>(n);
    m_inverse = std::make_unique<FftEngine>(n, FftEngine::Direction::Inverse);
    m_block.resize(n);
    for (std::size_t i = 0; i < m_taps.size(); ++i)
        m_block[(n + i - half) % n] = m_taps[i];
    m_forward->execute(m_block, m_block);
    m_response.resize(n);
    for (int i = 0; i < n; ++i)
        m_response[i] = m_block[i].real() / n;
}

std::vector<Complex> BandTrimmer::processStream(std::span<const Complex> in)
{
    if (passthrough())
        return {in.begin(), in.end()};
    if (!m_forward)
        resetStream();
    m_hist.insert(m_hist.end(), in.begin(), in.end());
    return filterPending(false);
}

std::vector<Complex> BandTrimmer::filterPending(bool final)
{
    const std::size_t n = m_block.size();
    const std::size_t overlap = m_taps.size() - 1;
    const std::size_t step = n - overlap;
    if (final)
        m_hist.resize(m_hist.size() + overlap / 2); // right edge
    else if (m_hist.size() < n)
        return {};

    const std::size_t available = m_hist.size() - overlap;
    const std::size_t count = final ? available : available / step * step;
    std::vector<Complex> out;
    out.reserve(count);
    for (std::size_t start = 0; start < count; start += step) {
        if (start + n > m_hist.size())
            m_hist.resize(start + n); // last partial block only
        m_forward->execute(std::span(m_hist).subspan(start, n), m_block);
        for (std::size_t i = 0; i < n; ++i)
            m_block[i] *= m_response[i];
        m_inverse->execute(m_block, m_block);
        // Circular wrap affects only the outer half-filter on each side.
        const auto first = m_block.begin() + overlap / 2;
        out.insert(out.end(), first, first + std::min(step, count - start));
    }
    if (final)
        resetStream();
    else
        m_hist.erase(m_hist.begin(), m_hist.begin() + count);
    return out;
}

std::vector<Complex> BandTrimmer::flushStream()
{
    return m_forward ? filterPending(true) : std::vector<Complex>{};
}

} // namespace duality
