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

    lastInteriorIndex = activeNodeCount - 2;
    dtSquared = dt * dt;
    inverseNodalMass = 1.0 / (p.linearDensityKgPerMetre * dx);
    sigma1Coefficient = p.sigma1MetresSquaredPerSecond * dt / (dx * dx);
    tridiagonalOffDiagonal = -sigma1Coefficient;
    if (!finite(dtSquared) || !finite(inverseNodalMass)
        || !finite(sigma1Coefficient) || !finite(tridiagonalOffDiagonal))
        return false;

    const auto prepareInterpolation = [this](double position,
        std::size_t& left, std::size_t& right, double& fraction)
    {
        const auto grid = std::clamp(position / p.lengthMetres, 0.0, 1.0)
            * static_cast<double>(activeNodeCount - 1);
        left = static_cast<std::size_t>(grid);
        right = std::min(left + 1, activeNodeCount - 1);
        fraction = grid - static_cast<double>(left);
    };
    prepareInterpolation(0.92 * p.lengthMetres,
        pickupLeft, pickupRight, pickupFraction);
    prepareInterpolation(p.strikePosition * p.lengthMetres,
        hammerLeft, hammerRight, hammerFraction);

    const auto prepareThomasFactors = [this](double extraSigma0dt,
        std::array<double, nodeCount>& upper,
        std::array<double, nodeCount>& inverseDiagonal)
    {
        upper.fill(0.0);
        inverseDiagonal.fill(0.0);
        const auto diagonal = 1.0 + sigma0dt + extraSigma0dt
            + 2.0 * sigma1Coefficient;
        auto denominator = diagonal;
        if (!std::isfinite(denominator) || denominator <= 1.0e-15)
            return false;
        upper[1] = tridiagonalOffDiagonal / denominator;
        inverseDiagonal[1] = 1.0 / denominator;
        for (std::size_t i = 2; i <= lastInteriorIndex; ++i)
        {
            denominator = diagonal - tridiagonalOffDiagonal * upper[i - 1];
            if (!std::isfinite(denominator) || denominator <= 1.0e-15)
                return false;
            upper[i] = tridiagonalOffDiagonal / denominator;
            inverseDiagonal[i] = 1.0 / denominator;
        }
        return true;
    };
    if (!prepareThomasFactors(0.0, tridiagonalUpperNormal, tridiagonalInverseNormal)
        || !prepareThomasFactors(18.0 * dt, tridiagonalUpperReleased,
                                 tridiagonalInverseReleased))
        return false;

    reset();
    prepared = true;
    return true;
}

void StiffString::reset() noexcept
{
    bufferA.fill(0.0);
    bufferB.fill(0.0);
    bufferC.fill(0.0);
    previous = bufferA.data();
    current = bufferB.data();
    next = bufferC.data();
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

double StiffString::interpolatePickup(const double* values) const noexcept
{
    return values[pickupLeft] + pickupFraction
        * (values[pickupRight] - values[pickupLeft]);
}

double StiffString::interpolateHammer(const double* values) const noexcept
{
    return values[hammerLeft] + hammerFraction
        * (values[hammerRight] - values[hammerLeft]);
}

void StiffString::advanceString(double hammerForceNewtons, double bridgeReactionForceNewtons) noexcept
{
    const auto effectiveSigma0dt = sigma0dt + (released ? 18.0 * dt : 0.0);
    const auto hammerForceScale = hammerForceNewtons * inverseNodalMass;
    const auto bridgeForceScale = bridgeReactionForceNewtons * inverseNodalMass;
    const auto lastInterior = lastInteriorIndex;
    const auto r = sigma1Coefficient;
    const auto offDiagonal = tridiagonalOffDiagonal;
    const auto& upper = released ? tridiagonalUpperReleased : tridiagonalUpperNormal;
    const auto& inverseDiagonal = released
        ? tridiagonalInverseReleased : tridiagonalInverseNormal;

    next[0] = 0.0;
    next[activeNodeCount - 1] = 0.0;

    const auto makeRhs = [&](std::size_t i, double d2, double d4, double previousD2)
    {
        return 2.0 * current[i] - (1.0 - effectiveSigma0dt) * previous[i]
             + lambdaSquared * d2 - muSquared * d4 - r * previousD2
             + (hammerForceScale * hammerWeights[i]
                + bridgeForceScale * bridgeWeights[i]) * dtSquared;
    };

    if (lastInterior == 1)
    {
        const auto d2 = -2.0 * current[1];
        const auto d4 = 4.0 * current[1];
        const auto previousD2 = -2.0 * previous[1];
        tridiagonalRhs[1] = makeRhs(1, d2, d4, previousD2)
            * inverseDiagonal[1];
    }
    else
    {
        // Boundary stencils are isolated from the hot interior loop. This
        // removes four per-node branches from the normal case while retaining
        // the exact same finite-difference boundary equations.
        {
            constexpr std::size_t i = 1;
            const auto d2 = -2.0 * current[i] + current[i + 1];
            const auto d4 = 5.0 * current[i] - 4.0 * current[i + 1]
                          + current[i + 2];
            const auto previousD2 = -2.0 * previous[i] + previous[i + 1];
            const auto rhs = makeRhs(i, d2, d4, previousD2);
            tridiagonalRhs[i] = rhs * inverseDiagonal[i];
        }

        for (std::size_t i = 2; i < lastInterior; ++i)
        {
            const auto d2 = current[i - 1] - 2.0 * current[i] + current[i + 1];
            const auto d4 = current[i - 2] - 4.0 * current[i - 1]
                          + 6.0 * current[i] - 4.0 * current[i + 1]
                          + current[i + 2];
            const auto previousD2 = previous[i - 1] - 2.0 * previous[i]
                                   + previous[i + 1];
            const auto rhs = makeRhs(i, d2, d4, previousD2);
            tridiagonalRhs[i] = (rhs - offDiagonal * tridiagonalRhs[i - 1])
                              * inverseDiagonal[i];
        }

        const auto i = lastInterior;
        const auto d2 = current[i - 1] - 2.0 * current[i];
        const auto d4 = current[i - 2] - 4.0 * current[i - 1]
                      + 5.0 * current[i];
        const auto previousD2 = previous[i - 1] - 2.0 * previous[i];
        const auto rhs = makeRhs(i, d2, d4, previousD2);
        tridiagonalRhs[i] = (rhs - offDiagonal * tridiagonalRhs[i - 1])
                          * inverseDiagonal[i];
    }
    next[lastInterior] = tridiagonalRhs[lastInterior];
    for (std::size_t i = lastInterior; i-- > 1;)
        next[i] = tridiagonalRhs[i] - upper[i] * next[i + 1];

    auto* oldPrevious = previous;
    previous = current;
    current = next;
    next = oldPrevious;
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
    for (int step = 0; step < substeps; ++step)
    {
        auto bridgeReactionForce = fixedBridgeReactionForceNewtons;
        if (bridge != nullptr)
        {
            const auto pickupDisplacement = interpolatePickup(current);
            const auto pickupVelocity = (pickupDisplacement
                - interpolatePickup(previous)) * internalSampleRate;
            bridgeReactionForce = bridge->reactionForce(
                pickupDisplacement, pickupVelocity, dt);
            accumulatedBridgeForce += bridge->forceOnBridgeNewtons();
        }

        double force = 0.0;
        if (hammerActive)
        {
            const auto stringAtHammer = interpolateHammer(current);
            const auto compression = hammerPosition - stringAtHammer;
            if (compression > 0.0)
            {
                const auto stringVelocity = (stringAtHammer
                    - interpolateHammer(previous)) * internalSampleRate;
                const auto compressionRate = hammerVelocity - stringVelocity;
                double compressionPower = 0.0;
                double compressionPowerRate = 0.0;
                if (p.feltExponent == 2.5)
                {
                    const auto root = std::sqrt(compression);
                    const auto compressionTimesRoot = compression * root;
                    compressionPower = compression * compressionTimesRoot;
                    compressionPowerRate = 2.5 * compressionTimesRoot * compressionRate;
                }
                else
                {
                    compressionPower = std::pow(compression, p.feltExponent);
                    compressionPowerRate = p.feltExponent
                        * std::pow(compression, p.feltExponent - 1.0) * compressionRate;
                }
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

    const auto velocity = (interpolatePickup(current)
                         - interpolatePickup(previous)) * internalSampleRate;
    return std::isfinite(velocity) ? velocity : 0.0;
}

double StiffString::bridgePickupDisplacementMetres() const noexcept
{
    return prepared ? interpolatePickup(current) : 0.0;
}

double StiffString::bridgePickupVelocityMetresPerSecond() const noexcept
{
    if (!prepared)
        return 0.0;
    return (interpolatePickup(current)
          - interpolatePickup(previous)) * internalSampleRate;
}
} // namespace gameand::physics
