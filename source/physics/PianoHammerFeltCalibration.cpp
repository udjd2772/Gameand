#include "PianoHammerFeltCalibration.h"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace gameand::physics
{
PianoHammerFeltParameters PianoHammerFeltCalibration::fromMidiNote(int midiNote) noexcept
{
    struct Anchor { double note, f0, d, p, epsilon, tau, radius; };
    // Stulov (1995), Tables I-II: A1/A37/A73 medium hammers.
    // F0 is converted from kN to N; d is the paper's string diameter.
    constexpr Anchor a[] = {
        {21.0, 200600.0, 4.9e-3, 2.95, 0.947, 11.5e-6, 17.0e-3},
        {57.0,   9430.0, 1.075e-3, 3.40, 0.968,  5.5e-6, 11.0e-3},
        {93.0,   9310.0, 0.875e-3, 3.12, 0.985,  2.1e-6,  5.0e-3}
    };

    const auto note = std::clamp(static_cast<double>(midiNote), 21.0, 93.0);
    const std::size_t upper = note <= 57.0 ? 1 : 2;
    const auto& lo = a[upper - 1];
    const auto& hi = a[upper];
    const auto t = (note - lo.note) / (hi.note - lo.note);

    // Preserve the measured anchor values exactly. exp(log(x)) can drift by
    // a few ULPs, putting the 17 mm / 5 mm endpoint outside strict bounds.
    const auto logInterpolate = [t](double x, double y)
    {
        if (t <= 0.0)
            return x;
        if (t >= 1.0)
            return y;
        return std::exp(std::log(x) + t * (std::log(y) - std::log(x)));
    };

    return {
        logInterpolate(lo.f0, hi.f0),
        logInterpolate(lo.d, hi.d),
        lo.p + t * (hi.p - lo.p),
        lo.epsilon + t * (hi.epsilon - lo.epsilon),
        logInterpolate(lo.tau, hi.tau),
        logInterpolate(lo.radius, hi.radius)
    };
}
} // namespace gameand::physics
