#include "StiffString.h"

#include <algorithm>
#include <cmath>

namespace gameand::physics
{
bool StiffString::prepare(double newSampleRate, const Parameters& parameters)
{
    prepared = false;
    const auto finite = [](double value) { return std::isfinite(value); };
    if (!finite(newSampleRate) || newSampleRate < 22050.0 || newSampleRate > 192000.0
        || !finite(parameters.lengthMetres) || parameters.lengthMetres <= 0.0
        || !finite(parameters.tensionNewtons) || parameters.tensionNewtons <= 0.0
        || !finite(parameters.linearDensityKgPerMetre) || parameters.linearDensityKgPerMetre <= 0.0
        || !finite(parameters.bendingStiffnessNm2) || parameters.bendingStiffnessNm2 < 0.0
        || !finite(parameters.sigma0PerSecond) || parameters.sigma0PerSecond < 0.0
        || !finite(parameters.sigma1MetresSquaredPerSecond)
        || parameters.sigma1MetresSquaredPerSecond < 0.0
        || !finite(parameters.hammerMassKg) || parameters.hammerMassKg <= 0.0
        || !finite(parameters.feltStiffness) || parameters.feltStiffness <= 0.0
        || !finite(parameters.feltExponent) || parameters.feltExponent < 1.0
        || parameters.feltExponent > 4.0
        || !finite(parameters.feltDamping) || parameters.feltDamping < 0.0
        || !finite(parameters.strikePosition)
        || parameters.strikePosition <= 0.0 || parameters.strikePosition >= 1.0)
        return false;

    p = parameters;
    sampleRate = newSampleRate;
    dt = 1.0 / sampleRate;
    dx = p.lengthMetres / static_cast<double>(nodeCount - 1);

    const auto waveSpeedSquared = p.tensionNewtons / p.linearDensityKgPerMetre;
    const auto kappaSquared = p.bendingStiffnessNm2 / p.linearDensityKgPerMetre;
    lambdaSquared = waveSpeedSquared * dt * dt / (dx * dx);
    muSquared = kappaSquared * dt * dt / (dx * dx * dx * dx);
    sigma0dt = p.sigma0PerSecond * dt;
    sigma1Scale = 2.0 * p.sigma1MetresSquaredPerSecond * dt / (dx * dx);

    // Conservative explicit-scheme stability bound for the undamped stiff string.
    // Reject rather than silently clamp physical parameters or run an unstable solver.
    if (!finite(lambdaSquared) || !finite(muSquared) || !finite(sigma0dt)
        || !finite(sigma1Scale) || lambdaSquared + 4.0 * muSquared >= 0.98)
        return false;

    reset();
    prepared = true;
    return true;
}

void StiffString::reset() noexcept
{
    previous.fill(0.0);
    current.fill(0.0);
    next.fill(0.0);
    hammerPosition = 0.0;
    hammerVelocity = 0.0;
    lastHammerForce = 0.0;
    hammerActive = false;
    released = false;
}

void StiffString::strike(double velocityMetresPerSecond) noexcept
{
    if (!prepared || !std::isfinite(velocityMetresPerSecond) || velocityMetresPerSecond <= 0.0)
        return;
    hammerPosition = 0.0;
    hammerVelocity = std::clamp(velocityMetresPerSecond, 0.05, 8.0);
    hammerActive = true;
    released = false;
    lastHammerForce = 0.0;
}

void StiffString::release() noexcept
{
    if (prepared)
        released = true;
}

double StiffString::interpolate(const std::array<double, nodeCount>& values,
                                double position) const noexcept
{
    const auto gridPosition = std::clamp(position / p.lengthMetres, 0.0, 1.0)
                            * static_cast<double>(nodeCount - 1);
    const auto left = static_cast<std::size_t>(gridPosition);
    const auto right = std::min(left + 1, nodeCount - 1);
    const auto fraction = gridPosition - static_cast<double>(left);
    return values[left] + fraction * (values[right] - values[left]);
}

void StiffString::advanceString(double pointForceNewtons) noexcept
{
    const auto effectiveSigma0dt = sigma0dt + (released ? 18.0 * dt : 0.0);
    const auto invOnePlusDamping = 1.0 / (1.0 + effectiveSigma0dt);
    const auto forceScale = pointForceNewtons / (p.linearDensityKgPerMetre * dx);
    const auto strikeGrid = p.strikePosition * static_cast<double>(nodeCount - 1);
    const auto forceLeft = static_cast<std::size_t>(strikeGrid);
    const auto forceRight = std::min(forceLeft + 1, nodeCount - 1);
    const auto forceFraction = strikeGrid - static_cast<double>(forceLeft);

    next[0] = 0.0;
    next[nodeCount - 1] = 0.0;

    // Simply-supported string termination: y=0 at each end. For the
    // fourth-order bending stencil, odd ghost extension enforces zero
    // curvature at the boundary (rather than the zero-slope condition
    // introduced by an even extension / clamped-end assumption).
    const auto sample = [this](int index) noexcept
    {
        if (index < 0)
            return -current[static_cast<std::size_t>(-index)];
        if (index >= static_cast<int>(nodeCount))
            return -current[nodeCount - 1
                - static_cast<std::size_t>(index - static_cast<int>(nodeCount - 1))];
        return current[static_cast<std::size_t>(index)];
    };

    for (std::size_t i = 1; i + 1 < nodeCount; ++i)
    {
        const auto j = static_cast<int>(i);
        const auto d2 = sample(j - 1) - 2.0 * current[i] + sample(j + 1);
        const auto d4 = sample(j - 2) - 4.0 * sample(j - 1) + 6.0 * current[i]
                      - 4.0 * sample(j + 1) + sample(j + 2);
        const auto previousD2 = previous[i - 1] - 2.0 * previous[i] + previous[i + 1];
        const auto stiffnessTerm = -muSquared * d4;
        const auto frequencyLoss = sigma1Scale * (d2 - previousD2);
        auto accelerationStep = lambdaSquared * d2 + stiffnessTerm + frequencyLoss;
        if (i == forceLeft)
            accelerationStep += forceScale * (1.0 - forceFraction) * dt * dt;
        if (i == forceRight)
            accelerationStep += forceScale * forceFraction * dt * dt;

        next[i] = (2.0 * current[i] - (1.0 - effectiveSigma0dt) * previous[i]
                   + accelerationStep) * invOnePlusDamping;
    }

    previous.swap(current);
    current.swap(next);
}

double StiffString::renderOneSample() noexcept
{
    if (!prepared)
        return 0.0;

    double force = 0.0;
    if (hammerActive)
    {
        const auto stringAtHammer = interpolate(current, p.strikePosition);
        const auto compression = hammerPosition - stringAtHammer;
        if (compression > 0.0)
        {
            const auto stringVelocity = (stringAtHammer - interpolate(previous, p.strikePosition)) * sampleRate;
            const auto compressionRate = hammerVelocity - stringVelocity;
            const auto elastic = p.feltStiffness * std::pow(compression, p.feltExponent);
            const auto dissipative = p.feltDamping * std::max(0.0, compressionRate);
            force = std::max(0.0, elastic + dissipative);
            force = std::min(force, 5000.0);
            hammerVelocity -= (force / p.hammerMassKg) * dt;
            hammerPosition += hammerVelocity * dt;
            if (hammerVelocity <= 0.0 && force < 1.0e-5)
                hammerActive = false;
        }
        else
        {
            hammerPosition += hammerVelocity * dt;
            if (hammerPosition > 0.02)
                hammerActive = false;
        }
    }

    lastHammerForce = force;
    advanceString(force);

    // Bridge-proximal transverse velocity proxy, not final radiated sound.
    const auto pickupPosition = 0.92 * p.lengthMetres;
    const auto velocity = (interpolate(current, pickupPosition)
                         - interpolate(previous, pickupPosition)) * sampleRate;
    return std::isfinite(velocity) ? velocity : 0.0;
}
} // namespace gameand::physics
