#pragma once

namespace gameand::physics
{
struct PianoStringLossCoefficients
{
    double sigma0PerSecond = 0.0;
    double sigma1MetresSquaredPerSecond = 0.0;
};

// Key-dependent empirical loss law fitted from measured grand-piano strings
// by Bensa et al. (JASA 114, 2003), Eqs. 37a-37b.
class PianoStringLoss
{
public:
    static PianoStringLossCoefficients fromFundamentalHz(double fundamentalHz) noexcept;
};
} // namespace gameand::physics
