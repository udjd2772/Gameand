#include "MovingBridgeString.h"

#include <algorithm>
#include <cmath>

namespace gameand::physics
{
bool MovingBridgeString::prepare(const Parameters& parameters) noexcept
{
    prepared = false;
    const auto finite = [](double value) { return std::isfinite(value); };
    if (!finite(parameters.sampleRate) || parameters.sampleRate < 22050.0 || parameters.sampleRate > 192000.0
        || !finite(parameters.lengthMetres) || parameters.lengthMetres <= 0.05
        || !finite(parameters.tensionNewtons) || parameters.tensionNewtons <= 0.0
        || !finite(parameters.linearDensityKgPerMetre) || parameters.linearDensityKgPerMetre <= 0.0
        || !finite(parameters.bendingStiffnessNm2) || parameters.bendingStiffnessNm2 < 0.0
        || !finite(parameters.stringLossPerSecond) || parameters.stringLossPerSecond < 0.0
        || !finite(parameters.sigma1MetresSquaredPerSecond) || parameters.sigma1MetresSquaredPerSecond < 0.0
        || !finite(parameters.hammerMassKg) || parameters.hammerMassKg <= 0.0
        || !finite(parameters.feltStiffness) || parameters.feltStiffness <= 0.0
        || !finite(parameters.feltExponent) || parameters.feltExponent < 1.0 || parameters.feltExponent > 4.0
        || !finite(parameters.initialHammerGapMetres) || parameters.initialHammerGapMetres <= 0.0
        || !finite(parameters.strikePosition) || parameters.strikePosition <= 0.0 || parameters.strikePosition >= 1.0
        || !finite(parameters.bridgeMassKg) || parameters.bridgeMassKg <= 0.0
        || !finite(parameters.bridgeAngularFrequency) || parameters.bridgeAngularFrequency <= 0.0
        || !finite(parameters.bridgeLossPerSecond) || parameters.bridgeLossPerSecond < 0.0)
        return false;

    p = parameters;
    position.fill(0.0);
    velocity.fill(0.0);
    stiffness.fill(0.0);
    damping.fill(0.0);
    modalMasses.fill(0.0);
    massCouplings.fill(0.0);
    frequencies.fill(0.0);
    strikeShapes.fill(0.0);
    modeCount = 0;
    lastContactForce = 0.0;
    hammerActive = false;

    const auto stringMass = p.linearDensityKgPerMetre * p.lengthMetres;
    const auto waveSpeedSquared = p.tensionNewtons / p.linearDensityKgPerMetre;
    const auto bendingSpeedSquared = p.bendingStiffnessNm2 / p.linearDensityKgPerMetre;
    const auto maximumFrequency = p.sampleRate * 0.32;

    for (std::size_t n = 1; n <= maximumModes; ++n)
    {
        const auto k = static_cast<double>(n) * pi / p.lengthMetres;
        const auto omegaSquared = waveSpeedSquared * k * k + bendingSpeedSquared * k * k * k * k;
        const auto frequency = std::sqrt(omegaSquared) / (2.0 * pi);
        if (!finite(frequency) || frequency >= maximumFrequency)
            break;
        frequencies[modeCount] = frequency;
        strikeShapes[modeCount] = std::sin(static_cast<double>(n) * pi * p.strikePosition);
        const auto dof = modeCount + 1;
        const auto modalMass = stringMass * 0.5;
        modalMasses[modeCount] = modalMass;
        stiffness[dof] = modalMass * omegaSquared;
        const auto sigma = p.stringLossPerSecond + p.sigma1MetresSquaredPerSecond * k * k;
        damping[dof] = 2.0 * modalMass * sigma;
        massCouplings[modeCount] = stringMass
            * ((n % 2 == 1) ? 1.0 : -1.0) / (static_cast<double>(n) * pi);
        ++modeCount;
    }
    if (modeCount < 1)
        return false;

    bridgeIndex = modeCount + 1;
    bridgeMassMatrix = p.bridgeMassKg + stringMass / 3.0;
    schurComplement = bridgeMassMatrix;
    for (std::size_t n = 0; n < modeCount; ++n)
        schurComplement -= massCouplings[n] * massCouplings[n] / modalMasses[n];
    if (!finite(schurComplement) || schurComplement <= 0.0)
    {
        modeCount = 0;
        return false;
    }

    stiffness[bridgeIndex] = p.tensionNewtons / p.lengthMetres
        + p.bridgeMassKg * p.bridgeAngularFrequency * p.bridgeAngularFrequency;
    damping[bridgeIndex] = 2.0 * p.bridgeMassKg * p.bridgeLossPerSecond;

    // Velocity-Verlet stability bound. Retained modes are limited to 0.32 Fs
    // and substepped until the highest retained modal phase increment is small.
    substeps = 1;
    const auto highest = frequencies[modeCount - 1];
    while (highest / (p.sampleRate * static_cast<double>(substeps)) > 0.075 && substeps < 16)
        ++substeps;
    if (highest / (p.sampleRate * static_cast<double>(substeps)) > 0.075)
    {
        modeCount = 0;
        return false;
    }
    substepSeconds = 1.0 / (p.sampleRate * static_cast<double>(substeps));
    prepared = true;
    reset();
    return true;
}

void MovingBridgeString::reset() noexcept
{
    position.fill(0.0);
    velocity.fill(0.0);
    position[0] = -p.initialHammerGapMetres;
    lastContactForce = 0.0;
    hammerActive = false;
}

void MovingBridgeString::strike(double hammerVelocityMetresPerSecond) noexcept
{
    if (!prepared || !std::isfinite(hammerVelocityMetresPerSecond)
        || hammerVelocityMetresPerSecond <= 0.0)
        return;
    reset();
    velocity[0] = std::clamp(hammerVelocityMetresPerSecond, 0.01, 8.0);
    hammerActive = true;
}

double MovingBridgeString::stringDisplacementAtStrike(const Vector& state) const noexcept
{
    double displacement = state[bridgeIndex] * p.strikePosition;
    for (std::size_t n = 0; n < modeCount; ++n)
        displacement += state[n + 1] * strikeShapes[n];
    return displacement;
}

void MovingBridgeString::evaluateAcceleration(const Vector& x, const Vector& v,
                                               Vector& acceleration,
                                               double& contactForce) const noexcept
{
    Vector generalizedForce {};
    const auto compression = x[0] - stringDisplacementAtStrike(x);
    contactForce = hammerActive && compression > 0.0
        ? p.feltStiffness * std::pow(compression, p.feltExponent) : 0.0;
    if (!std::isfinite(contactForce))
        contactForce = 0.0;

    generalizedForce[0] = -contactForce;
    for (std::size_t n = 0; n < modeCount; ++n)
        generalizedForce[n + 1] = contactForce * strikeShapes[n];
    generalizedForce[bridgeIndex] = contactForce * p.strikePosition;

    const auto hammerForce = generalizedForce[0] - damping[0] * v[0];
    acceleration[0] = hammerForce / p.hammerMassKg;

    double bridgeRightHandSide = generalizedForce[bridgeIndex]
        - stiffness[bridgeIndex] * x[bridgeIndex]
        - damping[bridgeIndex] * v[bridgeIndex];
    for (std::size_t n = 0; n < modeCount; ++n)
    {
        const auto dof = n + 1;
        generalizedForce[dof] -= stiffness[dof] * x[dof] + damping[dof] * v[dof];
        bridgeRightHandSide -= massCouplings[n] / modalMasses[n] * generalizedForce[dof];
    }

    acceleration[bridgeIndex] = bridgeRightHandSide / schurComplement;
    for (std::size_t n = 0; n < modeCount; ++n)
    {
        const auto dof = n + 1;
        acceleration[dof] = (generalizedForce[dof]
            - massCouplings[n] * acceleration[bridgeIndex]) / modalMasses[n];
    }
}

double MovingBridgeString::renderOneSample() noexcept
{
    if (!prepared)
        return 0.0;
    Vector acceleration {};
    Vector nextAcceleration {};
    double force = 0.0;
    double nextForce = 0.0;
    for (int step = 0; step < substeps; ++step)
    {
        evaluateAcceleration(position, velocity, acceleration, force);
        for (std::size_t i = 0; i <= bridgeIndex; ++i)
        {
            velocity[i] += 0.5 * substepSeconds * acceleration[i];
            position[i] += substepSeconds * velocity[i];
        }
        evaluateAcceleration(position, velocity, nextAcceleration, nextForce);
        for (std::size_t i = 0; i <= bridgeIndex; ++i)
            velocity[i] += 0.5 * substepSeconds * nextAcceleration[i];
        lastContactForce = nextForce;
        if (hammerActive && nextForce <= 0.0 && position[0] > 0.0)
            hammerActive = false;
    }
    return std::isfinite(velocity[bridgeIndex]) ? velocity[bridgeIndex] : 0.0;
}

double MovingBridgeString::totalStoredEnergyJoules() const noexcept
{
    if (!prepared)
        return 0.0;
    const auto stringMass = p.linearDensityKgPerMetre * p.lengthMetres;
    double energy = 0.5 * p.hammerMassKg * velocity[0] * velocity[0];
    for (std::size_t n = 0; n < modeCount; ++n)
    {
        const auto dof = n + 1;
        energy += 0.5 * modalMasses[n] * velocity[dof] * velocity[dof]
                + massCouplings[n] * velocity[dof] * velocity[bridgeIndex]
                + 0.5 * stiffness[dof] * position[dof] * position[dof];
    }
    energy += 0.5 * bridgeMassMatrix * velocity[bridgeIndex] * velocity[bridgeIndex]
            + 0.5 * stiffness[bridgeIndex] * position[bridgeIndex] * position[bridgeIndex];

    const auto compression = position[0] - stringDisplacementAtStrike(position);
    if (compression > 0.0)
        energy += p.feltStiffness * std::pow(compression, p.feltExponent + 1.0)
                / (p.feltExponent + 1.0);
    (void) stringMass;
    return std::isfinite(energy) ? energy : 0.0;
}

double MovingBridgeString::bridgeDisplacementMetres() const noexcept
{
    return prepared ? position[bridgeIndex] : 0.0;
}

double MovingBridgeString::bridgeVelocityMetresPerSecond() const noexcept
{
    return prepared ? velocity[bridgeIndex] : 0.0;
}

double MovingBridgeString::bridgeReactionForceNewtons() const noexcept
{
    if (!prepared)
        return 0.0;
    Vector acceleration {};
    double force = 0.0;
    evaluateAcceleration(position, velocity, acceleration, force);
    const auto stringMass = p.linearDensityKgPerMetre * p.lengthMetres;
    double inertial = (stringMass / 3.0) * acceleration[bridgeIndex];
    for (std::size_t n = 0; n < modeCount; ++n)
        inertial += massCouplings[n] * acceleration[n + 1];
    return -(inertial + p.tensionNewtons / p.lengthMetres * position[bridgeIndex]);
}

double MovingBridgeString::modalFrequencyHz(std::size_t mode) const noexcept
{
    return mode < modeCount ? frequencies[mode] : 0.0;
}
} // namespace gameand::physics
