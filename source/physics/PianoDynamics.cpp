#include "PianoDynamics.h"

#include <algorithm>
#include <cmath>

namespace gameand::physics
{
double PianoDynamics::hammerVelocityFromMidiVelocity(int midiVelocity) noexcept
{
    if (midiVelocity <= 0)
        return 0.0;

    constexpr double midiOffset = 57.96;
    constexpr double midiLogSlope = 71.3;
    constexpr double minimumHammerVelocity = 0.15;
    constexpr double maximumHammerVelocity = 7.0;
    const auto clampedMidiVelocity = std::clamp(midiVelocity, 1, 127);
    const auto hammerVelocity = std::pow(10.0,
        (static_cast<double>(clampedMidiVelocity) - midiOffset) / midiLogSlope);
    return std::clamp(hammerVelocity, minimumHammerVelocity, maximumHammerVelocity);
}
} // namespace gameand::physics
