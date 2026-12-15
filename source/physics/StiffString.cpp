#include "StiffString.h"
#include "PassiveStringBridge.h"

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
        || !finite(parameters.feltRelaxationSeconds) || parameters.feltRelaxationSeconds < 0.0
        || !finite(parameters.strikePosition)
        || parameters.strikePosition <= 0.0 || parameters.strikePosition >= 1.0)
        return false;

    p = parameters;
    sampleRate = newSampleRate;

    // Choose the finest grid that satisfies the explicit stiff-string CFL
    // bound. High notes require fewer spatial points and, when necessary,
    // internal substeps. Arrays remain fixed-size; no render-thread allocation.
    const auto waveSpeedSquared = p.tensionNewtons / p.linearDensityKgPerMetre;
    const auto kappaSquared = p.bendingStiffnessNm2 / p.linearDensityKgPerMetre;
    bool stableGridFound = false;
    for (int candidateSubsteps = 1; candidateSubsteps <= 32 && !stableGridFound; ++candidateSubsteps)
    {
        const auto candidateDt = 1.0 / (sampleRate * static_cast<double>(candidateSubsteps));
        for (std::size_t candidateNodes = nodeCount; candidateNodes >= 3; --candidateNodes)
        {
            const auto candidateDx = p.lengthMetres / static_cast<double>(candidateNodes - 1);
            const auto lambda2 = waveSpeedSquared * candidateDt * candidateDt / (candidateDx * candidateDx);
            const auto mu2 = kappaSquared * candidateDt * candidateDt
                           / (candidateDx * candidateDx * candidateDx * candidateDx);
            if (std::isfinite(lambda2) && std::isfinite(mu2) && lambda2 + 4.0 * mu2 < 0.90)
            {
                activeNodeCount = candidateNodes;
                substeps = candidateSubsteps;
                dx = candidateDx;
                dt = candidateDt;
                lambdaSquared = lambda2;
                muSquared = mu2;
                stableGridFound = true;
                break;
            }
            if (candidateNodes == 3)
                break;
        }
    }
    if (!stableGridFound)
        return false;

    // A hammer loads a finite region, not a mathematical point. Precompute
    // and normalize a smooth footprint so total nodal force equals hammer force.
    hammerWeights.fill(0.0);
    bridgeWeights.fill(0.0);
    const auto hammerSigmaMetres = std::max(0.004, 1.5 * dx);
    double weightSum = 0.0;
    for (std::size_t i = 1; i + 1 < activeNodeCount; ++i)
    {
        const auto x = static_cast<double>(i) * dx;
        const auto distance = (x - p.strikePosition * p.lengthMetres) / hammerSigmaMetres;
        const auto weight = std::exp(-0.5 * distance * distance);
        hammerWeights[i] = weight;
        weightSum += weight;
    }
    if (!finite(weightSum) || weightSum <= 0.0)
        return false;
    for (std::size_t i = 1; i + 1 < activeNodeCount; ++i)
        hammerWeights[i] /= weightSum;

    const auto bridgePosition = 0.92 * p.lengthMetres;
    const auto bridgeSigmaMetres = std::max(0.002, 1.25 * dx);
    double bridgeWeightSum = 0.0;
    for (std::size_t i = 1; i + 1 < activeNodeCount; ++i)
    {
        const auto x = static_cast<double>(i) * dx;
        const auto distance = (x - bridgePosition) / bridgeSigmaMetres;
        bridgeWeights[i] = std::exp(-0.5 * distance * distance);
        bridgeWeightSum += bridgeWeights[i];
    }
    if (!finite(bridgeWeightSum) || bridgeWeightSum <= 0.0)
        return false;
    for (std::size_t i = 1; i + 1 < activeNodeCount; ++i)
        bridgeWeights[i] /= bridgeWeightSum;

    internalSampleRate = sampleRate * static_cast<double>(substeps);
    sigma0dt = p.sigma0PerSecond * dt;
    if (!finite(sigma0dt))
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
    lastBridgeForceAverage = 0.0;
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
                            * static_cast<double>(activeNodeCount - 1);
    const auto left = static_cast<std::size_t>(gridPosition);
    const auto right = std::min(left + 1, activeNodeCount - 1);
    const auto fraction = gridPosition - static_cast<double>(left);
    return values[left] + fraction * (values[right] - values[left]);
}

void StiffString::advanceString(double hammerForceNewtons, double bridgeReactionForceNewtons) noexcept
{
    const auto effectiveSigma0dt = sigma0dt + (released ? 18.0 * dt : 0.0);
    const auto hammerForceScale = hammerForceNewtons / (p.linearDensityKgPerMetre * dx);
    const auto bridgeForceScale = bridgeReactionForceNewtons / (p.linearDensityKgPerMetre * dx);
    const auto lastInterior = activeNodeCount - 2;
    // Keep the contact load on dynamic nodes. On a very coarse high-note grid,
    // distributing it to a fixed endpoint would otherwise discard most of the
    // hammer impulse instead of transferring it into the string.
    const auto r = p.sigma1MetresSquaredPerSecond * dt / (dx * dx);

    next[0] = 0.0;
    next[activeNodeCount - 1] = 0.0;

    const auto sample = [this](const auto& values, int index) noexcept
    {
        if (index < 0)
            return -values[static_cast<std::size_t>(-index)];
        if (index >= static_cast<int>(activeNodeCount))
            return -values[activeNodeCount - 1
                - static_cast<std::size_t>(index - static_cast<int>(activeNodeCount - 1))];
        return values[static_cast<std::size_t>(index)];
    };

    // Implicit discretization of 2*sigma1*y_xxt:
    // (1+sigma0*dt-r*D2)y(n+1)=RHS, r=sigma1*dt/dx^2.
    // Solve the symmetric tridiagonal system with fixed preallocated scratch arrays.
    const auto diagonal = 1.0 + effectiveSigma0dt + 2.0 * r;
    const auto offDiagonal = -r;

    for (std::size_t i = 1; i + 1 < activeNodeCount; ++i)
    {
        const auto j = static_cast<int>(i);
        const auto d2 = sample(current, j - 1) - 2.0 * current[i] + sample(current, j + 1);
        const auto d4 = sample(current, j - 2) - 4.0 * sample(current, j - 1) + 6.0 * current[i]
                      - 4.0 * sample(current, j + 1) + sample(current, j + 2);
        const auto previousD2 = sample(previous, j - 1) - 2.0 * previous[i]
                              + sample(previous, j + 1);
        auto rhs = 2.0 * current[i] - (1.0 - effectiveSigma0dt) * previous[i]
                 + lambdaSquared * d2 - muSquared * d4 - r * previousD2;
        rhs += (hammerForceScale * hammerWeights[i]
              + bridgeForceScale * bridgeWeights[i]) * dt * dt;
        tridiagonalRhs[i] = rhs;
    }

    auto denominator = diagonal;
    tridiagonalUpper[1] = offDiagonal / denominator;
    tridiagonalRhs[1] /= denominator;
    for (std::size_t i = 2; i <= lastInterior; ++i)
    {
        denominator = diagonal - offDiagonal * tridiagonalUpper[i - 1];
        tridiagonalUpper[i] = offDiagonal / denominator;
        tridiagonalRhs[i] = (tridiagonalRhs[i] - offDiagonal * tridiagonalRhs[i - 1])
                          / denominator;
    }

    next[lastInterior] = tridiagonalRhs[lastInterior];
    for (std::size_t i = lastInterior; i-- > 1;)
        next[i] = tridiagonalRhs[i] - tridiagonalUpper[i] * next[i + 1];

    previous.swap(current);
    current.swap(next);
}

double StiffString::renderOneSample(double bridgeReactionForceNewtons) noexcept
{
    return renderOneSampleImpl(bridgeReactionForceNewtons, nullptr);
}

double StiffString::renderOneSample(PassiveStringBridge& bridge) noexcept
{
    return renderOneSampleImpl(0.0, &bridge);
}

double StiffString::renderOneSampleImpl(double fixedBridgeReactionForceNewtons,
                                        PassiveStringBridge* bridge) noexcept
{
    if (!prepared)
        return 0.0;

    lastBridgeForceAverage = 0.0;
    double accumulatedBridgeForce = 0.0;
    constexpr double pickupFraction = 0.92;
    const auto pickupPosition = pickupFraction * p.lengthMetres;

    for (int step = 0; step < substeps; ++step)
    {
        auto bridgeReactionForce = fixedBridgeReactionForceNewtons;
        if (bridge != nullptr)
        {
            const auto pickupDisplacement = interpolate(current, pickupPosition);
            const auto pickupVelocity = (pickupDisplacement
                - interpolate(previous, pickupPosition)) * internalSampleRate;
            bridgeReactionForce = bridge->reactionForce(
                pickupDisplacement, pickupVelocity, dt);
            accumulatedBridgeForce += bridge->forceOnBridgeNewtons();
        }

        double force = 0.0;
        if (hammerActive)
        {
            const auto stringAtHammer = interpolate(current, p.strikePosition * p.lengthMetres);
            const auto compression = hammerPosition - stringAtHammer;
            if (compression > 0.0)
            {
                const auto stringVelocity = (stringAtHammer
                    - interpolate(previous, p.strikePosition * p.lengthMetres)) * internalSampleRate;
                const auto compressionRate = hammerVelocity - stringVelocity;
                const auto compressionPower = std::pow(compression, p.feltExponent);
                const auto compressionPowerRate = p.feltExponent
                    * std::pow(compression, p.feltExponent - 1.0) * compressionRate;
                const auto hereditaryForce = p.feltStiffness
                    * (compressionPower + p.feltRelaxationSeconds * compressionPowerRate);
                force = std::clamp(hereditaryForce, 0.0, 5000.0);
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
        advanceString(force, bridgeReactionForce);
    }

    if (bridge != nullptr)
        lastBridgeForceAverage = accumulatedBridgeForce / static_cast<double>(substeps);

    const auto velocity = (interpolate(current, pickupPosition)
                         - interpolate(previous, pickupPosition)) * internalSampleRate;
    return std::isfinite(velocity) ? velocity : 0.0;
}

double StiffString::bridgePickupDisplacementMetres() const noexcept
{
    return prepared ? interpolate(current, 0.92 * p.lengthMetres) : 0.0;
}

double StiffString::bridgePickupVelocityMetresPerSecond() const noexcept
{
    if (!prepared)
        return 0.0;
    return (interpolate(current, 0.92 * p.lengthMetres)
          - interpolate(previous, 0.92 * p.lengthMetres)) * internalSampleRate;
}
} // namespace gameand::physics
