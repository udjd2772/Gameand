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
        || !finite(parameters.frequencyDependentLoss) || parameters.frequencyDependentLoss < 0.0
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
    inverseMass.fill(0.0);
    frequencies.fill(0.0);
    strikeShapes.fill(0.0);
    lastContactForce = 0.0;
    hammerActive = false;

    bridgeIndex = 1;
    const auto stringMass = p.linearDensityKgPerMetre * p.lengthMetres;
    const auto bridgeMassIncludingString = p.bridgeMassKg + stringMass / 3.0;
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
        const auto shape = std::sin(static_cast<double>(n) * pi * p.strikePosition);
        strikeShapes[modeCount] = shape;
        const auto dof = modeCount + 1;
        const auto modalMass = stringMass * 0.5;
        stiffness[dof] = modalMass * omegaSquared;
        const auto sigma = p.stringLossPerSecond
                         + p.frequencyDependentLoss * omegaSquared;
        damping[dof] = 2.0 * modalMass * sigma;
        ++modeCount;
    }
    if (modeCount < 4)
        return false;

    bridgeIndex = modeCount + 1;
    const auto dimension = bridgeIndex + 1;
    inverseMass[matrixIndex(0, 0)] = p.hammerMassKg;
    for (std::size_t n = 0; n < modeCount; ++n)
    {
        const auto dof = n + 1;
        const auto modalMass = stringMass * 0.5;
        inverseMass[matrixIndex(dof, dof)] = modalMass;
        const auto signedCoupling = stringMass
            * ((n % 2 == 0) ? 1.0 : -1.0) / (static_cast<double>(n + 1) * pi);
        inverseMass[matrixIndex(dof, bridgeIndex)] = signedCoupling;
        inverseMass[matrixIndex(bridgeIndex, dof)] = signedCoupling;
    }
    inverseMass[matrixIndex(bridgeIndex, bridgeIndex)] = bridgeMassIncludingString;

    // The moving endpoint contributes T/L to the boundary stiffness. The
    // soundboard/bridge's own passive one-mode impedance is a provisional load.
    stiffness[bridgeIndex] = p.tensionNewtons / p.lengthMetres
        + p.bridgeMassKg * p.bridgeAngularFrequency * p.bridgeAngularFrequency;
    damping[bridgeIndex] = 2.0 * p.bridgeMassKg * p.bridgeLossPerSecond;

    if (!invertMassMatrix())
    {
        modeCount = 0;
        return false;
    }

    // Velocity-Verlet stability bound for the retained modal bandwidth.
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
    (void) dimension;
    return true;
}

bool MovingBridgeString::invertMassMatrix() noexcept
{
    Matrix work = inverseMass;
    Matrix result {};
    const auto dimension = bridgeIndex + 1;
    for (std::size_t i = 0; i < dimension; ++i)
        result[matrixIndex(i, i)] = 1.0;

    for (std::size_t column = 0; column < dimension; ++column)
    {
        auto pivot = column;
        auto largest = std::abs(work[matrixIndex(column, column)]);
        for (std::size_t row = column + 1; row < dimension; ++row)
        {
            const auto candidate = std::abs(work[matrixIndex(row, column)]);
            if (candidate > largest)
            {
                largest = candidate;
                pivot = row;
            }
        }
        if (!std::isfinite(largest) || largest < 1.0e-18)
            return false;
        if (pivot != column)
        {
            for (std::size_t j = 0; j < dimension; ++j)
            {
                std::swap(work[matrixIndex(column, j)], work[matrixIndex(pivot, j)]);
                std::swap(result[matrixIndex(column, j)], result[matrixIndex(pivot, j)]);
            }
        }
        const auto diagonal = work[matrixIndex(column, column)];
        for (std::size_t j = 0; j < dimension; ++j)
        {
            work[matrixIndex(column, j)] /= diagonal;
            result[matrixIndex(column, j)] /= diagonal;
        }
        for (std::size_t row = 0; row < dimension; ++row)
        {
            if (row == column)
                continue;
            const auto factor = work[matrixIndex(row, column)];
            for (std::size_t j = 0; j < dimension; ++j)
            {
                work[matrixIndex(row, j)] -= factor * work[matrixIndex(column, j)];
                result[matrixIndex(row, j)] -= factor * result[matrixIndex(column, j)];
            }
        }
    }
    inverseMass = result;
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
    const auto compression = p.initialHammerGapMetres + x[0]
                           - stringDisplacementAtStrike(x);
    contactForce = hammerActive && compression > 0.0
        ? p.feltStiffness * std::pow(compression, p.feltExponent) : 0.0;
    if (!std::isfinite(contactForce))
        contactForce = 0.0;

    generalizedForce[0] = -contactForce;
    for (std::size_t n = 0; n < modeCount; ++n)
        generalizedForce[n + 1] = contactForce * strikeShapes[n];
    generalizedForce[bridgeIndex] = contactForce * p.strikePosition;

    const auto dimension = bridgeIndex + 1;
    for (std::size_t row = 0; row < dimension; ++row)
    {
        generalizedForce[row] -= stiffness[row] * x[row] + damping[row] * v[row];
        acceleration[row] = 0.0;
        for (std::size_t column = 0; column < dimension; ++column)
            acceleration[row] += inverseMass[matrixIndex(row, column)]
                               * generalizedForce[column];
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
    double energy = 0.0;
    const auto dimension = bridgeIndex + 1;
    for (std::size_t row = 0; row < dimension; ++row)
        for (std::size_t column = 0; column < dimension; ++column)
        {
            double mass = 0.0;
            // Recover M from the precomputed inverse only for diagnostics is
            // unnecessary: kinetic energy is evaluated by solving M*a=F.
            (void) mass;
        }

    // Kinetic energy is computed from the analytically assembled mass matrix.
    const auto stringMass = p.linearDensityKgPerMetre * p.lengthMetres;
    energy += 0.5 * p.hammerMassKg * velocity[0] * velocity[0];
    for (std::size_t n = 0; n < modeCount; ++n)
    {
        const auto dof = n + 1;
        const auto modalMass = stringMass * 0.5;
        const auto coupling = stringMass * ((n % 2 == 0) ? 1.0 : -1.0)
                            / (static_cast<double>(n + 1) * pi);
        energy += 0.5 * modalMass * velocity[dof] * velocity[dof]
                + coupling * velocity[dof] * velocity[bridgeIndex];
    }
    energy += 0.5 * (p.bridgeMassKg + stringMass / 3.0)
        * velocity[bridgeIndex] * velocity[bridgeIndex];

    for (std::size_t i = 0; i <= bridgeIndex; ++i)
        energy += 0.5 * stiffness[i] * position[i] * position[i];

    const auto compression = p.initialHammerGapMetres + position[0]
                           - stringDisplacementAtStrike(position);
    if (compression > 0.0)
        energy += p.feltStiffness * std::pow(compression, p.feltExponent + 1.0)
                / (p.feltExponent + 1.0);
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
    const auto stringMass = p.linearDensityKgPerMetre * p.lengthMetres;
    double inertial = 0.0;
    // The endpoint reaction is the generalized string force at b, including
    // the moving-boundary inertial coupling and the tension boundary term.
    Vector acceleration {};
    double force = 0.0;
    evaluateAcceleration(position, velocity, acceleration, force);
    for (std::size_t n = 0; n < modeCount; ++n)
    {
        const auto coupling = stringMass * ((n % 2 == 0) ? 1.0 : -1.0)
                            / (static_cast<double>(n + 1) * pi);
        inertial += coupling * acceleration[n + 1];
    }
    return -(inertial + p.tensionNewtons / p.lengthMetres * position[bridgeIndex]);
}

double MovingBridgeString::modalFrequencyHz(std::size_t mode) const noexcept
{
    return mode < modeCount ? frequencies[mode] : 0.0;
}
} // namespace gameand::physics
