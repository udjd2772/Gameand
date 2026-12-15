#include "PassiveStringBridge.h"

#include <cmath>

namespace gameand::physics
{
bool PassiveStringBridge::prepare(const Parameters& parameters) noexcept
{
    prepared = false;
    const auto finite = [](double value) { return std::isfinite(value); };
    if (!finite(parameters.sampleRate) || parameters.sampleRate < 22050.0
        || parameters.sampleRate > 192000.0
        || !finite(parameters.stringModalMassKg) || parameters.stringModalMassKg <= 0.0
        || !finite(parameters.stringAngularFrequency) || parameters.stringAngularFrequency <= 0.0
        || !finite(parameters.bridgeModalMassKg) || parameters.bridgeModalMassKg <= 0.0
        || !finite(parameters.bridgeAngularFrequency) || parameters.bridgeAngularFrequency <= 0.0
        || !finite(parameters.couplingStiffnessNPerM) || parameters.couplingStiffnessNPerM < 0.0
        || !finite(parameters.couplingDampingNsPerM) || parameters.couplingDampingNsPerM < 0.0
        || !finite(parameters.stringLossPerSecond) || parameters.stringLossPerSecond < 0.0
        || !finite(parameters.bridgeLossPerSecond) || parameters.bridgeLossPerSecond < 0.0)
        return false;

    // The semi-implicit update must resolve the highest eigenfrequency of the
    // coupled 2x2 stiffness/mass system. Reject rather than silently clamp.
    const auto a = parameters.stringAngularFrequency * parameters.stringAngularFrequency
                 + parameters.couplingStiffnessNPerM / parameters.stringModalMassKg;
    const auto d = parameters.bridgeAngularFrequency * parameters.bridgeAngularFrequency
                 + parameters.couplingStiffnessNPerM / parameters.bridgeModalMassKg;
    const auto b = -parameters.couplingStiffnessNPerM
                 / std::sqrt(parameters.stringModalMassKg * parameters.bridgeModalMassKg);
    const auto largestEigenvalue = 0.5 * (a + d
        + std::sqrt((a - d) * (a - d) + 4.0 * b * b));
    const auto dt = 1.0 / parameters.sampleRate;
    if (!finite(largestEigenvalue) || largestEigenvalue <= 0.0
        || dt * std::sqrt(largestEigenvalue) >= 0.5)
        return false;

    p = parameters;
    reset();
    prepared = true;
    return true;
}

void PassiveStringBridge::reset() noexcept
{
    stringDisplacement = 0.0;
    stringVelocity = 0.0;
    bridgeDisplacement = 0.0;
    bridgeVelocity = 0.0;
}

double PassiveStringBridge::renderOneSample(double stringExcitationForceNewtons) noexcept
{
    if (!prepared || !std::isfinite(stringExcitationForceNewtons))
        return 0.0;

    const auto dt = 1.0 / p.sampleRate;
    const auto relativeDisplacement = stringDisplacement - bridgeDisplacement;
    const auto relativeVelocity = stringVelocity - bridgeVelocity;
    const auto couplingForce = p.couplingStiffnessNPerM * relativeDisplacement
                             + p.couplingDampingNsPerM * relativeVelocity;

    // Equal-and-opposite coupling forces make the spring energy internal to
    // the coupled system. Semi-implicit Euler is symplectic for the lossless
    // case; non-negative damping terms can only remove mechanical energy.
    const auto stringAcceleration = (stringExcitationForceNewtons - couplingForce)
        / p.stringModalMassKg
        - 2.0 * p.stringLossPerSecond * stringVelocity
        - p.stringAngularFrequency * p.stringAngularFrequency * stringDisplacement;
    const auto bridgeAcceleration = couplingForce / p.bridgeModalMassKg
        - 2.0 * p.bridgeLossPerSecond * bridgeVelocity
        - p.bridgeAngularFrequency * p.bridgeAngularFrequency * bridgeDisplacement;

    stringVelocity += stringAcceleration * dt;
    bridgeVelocity += bridgeAcceleration * dt;
    stringDisplacement += stringVelocity * dt;
    bridgeDisplacement += bridgeVelocity * dt;

    if (!std::isfinite(stringDisplacement) || !std::isfinite(stringVelocity)
        || !std::isfinite(bridgeDisplacement) || !std::isfinite(bridgeVelocity))
    {
        reset();
        return 0.0;
    }
    return bridgeVelocity;
}

double PassiveStringBridge::storedEnergyJoules() const noexcept
{
    if (!prepared)
        return 0.0;
    const auto relativeDisplacement = stringDisplacement - bridgeDisplacement;
    return 0.5 * p.stringModalMassKg * stringVelocity * stringVelocity
         + 0.5 * p.stringModalMassKg * p.stringAngularFrequency
             * p.stringAngularFrequency * stringDisplacement * stringDisplacement
         + 0.5 * p.bridgeModalMassKg * bridgeVelocity * bridgeVelocity
         + 0.5 * p.bridgeModalMassKg * p.bridgeAngularFrequency
             * p.bridgeAngularFrequency * bridgeDisplacement * bridgeDisplacement
         + 0.5 * p.couplingStiffnessNPerM
             * relativeDisplacement * relativeDisplacement;
}
} // namespace gameand::physics
