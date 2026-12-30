#pragma once

#include "core/Types.h"

#include <array>
#include <optional>
#include <span>

namespace duality {

// Tune above the requested frequency where possible, below at the upper
// hardware limit. The display, recorder and TX still use the requested centre.
std::optional<StreamParams> receiverTuning(const StreamParams &requested,
                                           RxCorrections corrections,
                                           Range frequencyRange);

// One instance per receive run, owned by its worker. No allocation in process().
class RxConditioner {
public:
    RxConditioner(const StreamParams &requested, RxCorrections corrections,
                  const StreamParams &hardware);
    void process(std::span<Complex> samples);

private:
    void updateBalance();
    void shift(std::span<Complex> samples);

    RxCorrections m_corrections;
    double m_alpha;
    std::size_t m_warmup;
    std::complex<double> m_dc{};

    // Estimate gain and quadrature error from centred second moments.
    std::size_t m_interval;
    std::size_t m_count = 0;
    double m_i = 0, m_q = 0, m_ii = 0, m_qq = 0, m_iq = 0;
    float m_leak = 0, m_gain = 1;

    std::array<Complex, 16> m_rotation{};
    std::size_t m_phase = 0;
    static constexpr int kTaps = 33;
    std::array<float, kTaps> m_taps{};
    std::array<Complex, kTaps * 2> m_history{};
    int m_pos = 0;
};

} // namespace duality
