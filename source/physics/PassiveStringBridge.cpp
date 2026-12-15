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
        || !finite(parameters.modalMassKg) || parameters.modalMassKg <= 0.0
        || !finite(parameters.angularFrequency) || parameters.angularFrequency <= 0.0
        || !finite(parameters.couplingStiffnessNPerM) || parameters.couplingStiffnessNPerM < 0.0
        || !finite(parameters.couplingDampingNsPerM) || parameters.couplingDampingNsPerM < 0.0
        || !finite(parameters.lossPerSecond) || parameters.lossPerSecond < 0.0)
        return false;

    const auto dt = 1.0 / parameters.sampleRate;
    const auto omegaSquared = parameters.angularFrequency * parameters.angularFrequency
        + parameters.couplingStiffnessNPerM / parameters.modalMassKg;
    if (!finite(omegaSquared) || dt * std::sqrt(omegaSquared) >= 0.5)
        return false;

    p = parameters;
    reset();
    prepared = true;
    return true;
}

void PassiveStringBridge::reset() noexcept
{
    bridgeDisplacement = 0.0;
    bridgeVelocity = 0.0;
    lastCouplingForce = 0.0;
    lastStringDisplacement = 0.0;
}

double PassiveStringBridge::reactionForce(double stringDisplacement,
                                          double stringVelocity) noexcept
{
    if (!prepared)
        return 0.0;
    return reactionForce(stringDisplacement, stringVelocity, 1.0 / p.sampleRate);
}

double PassiveStringBridge::reactionForce(double stringDisplacement,
                                          double stringVelocity,
                                          double timeStepSeconds) noexcept
{
    if (!prepared || !std::isfinite(stringDisplacement) || !std::isfinite(stringVelocity)
        || !std::isfinite(timeStepSeconds) || timeStepSeconds <= 0.0
        || timeStepSeconds > (1.0 / p.sampleRate) * (1.0 + 1.0e-9))
        return 0.0;

    const auto relativeDisplacement = stringDisplacement - bridgeDisplacement;
    const auto relativeVelocity = stringVelocity - bridgeVelocity;
    const auto forceOnBridge = p.couplingStiffnessNPerM * relativeDisplacement
                             + p.couplingDampingNsPerM * relativeVelocity;
    const auto acceleration = forceOnBridge / p.modalMassKg
        - 2.0 * p.lossPerSecond * bridgeVelocity
        - p.angularFrequency * p.angularFrequency * bridgeDisplacement;
    bridgeVelocity += acceleration * timeStepSeconds;
    bridgeDisplacement += bridgeVelocity * timeStepSeconds;
    lastCouplingForce = forceOnBridge;
    lastStringDisplacement = stringDisplacement;
    return -forceOnBridge;
}

double PassiveStringBridge::storedBridgeEnergyJoules() const noexcept
{
    if (!prepared)
        return 0.0;
    const auto relative = lastStringDisplacement - bridgeDisplacement;
    return 0.5 * p.modalMassKg * bridgeVelocity * bridgeVelocity
         + 0.5 * p.modalMassKg * p.angularFrequency * p.angularFrequency
             * bridgeDisplacement * bridgeDisplacement
         + 0.5 * p.couplingStiffnessNPerM * relative * relative;
}
} // namespace gameand::physics
