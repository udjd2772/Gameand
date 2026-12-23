#include "PianoStringLoss.h"

#include <algorithm>
#include <cmath>

namespace gameand::physics
{
PianoStringLossCoefficients PianoStringLoss::fromFundamentalHz(double fundamentalHz) noexcept
{
    if (!std::isfinite(fundamentalHz) || fundamentalHz <= 0.0)
        return {};

    // Bensa et al. (2003), Eqs. 37a-37b: coefficients fitted to measured
    // grand-piano string decay over the keyboard. sigma(k)=b1+b2*k^2.
    const auto sigma0 = std::max(0.0, 4.4e-3 * fundamentalHz - 4.0e-2);
    const auto sigma1 = 1.0e-6 * fundamentalHz + 1.0e-5;
    return {sigma0, sigma1};
}
} // namespace gameand::physics
