#pragma once

#include <array>
#include <cstddef>

namespace gameand::physics
{
class PassiveStringBridge;
/**
 * One simply-supported, damped stiff piano string with nonlinear felt-hammer contact.
 *
 * The transverse string state is advanced with a centered finite-difference
 * scheme for y_tt = c^2 y_xx - kappa^2 y_xxxx - 2*sigma0*y_t
 *                  + 2*sigma1*y_xxt + f/(linearDensity).
 *
 * This is a single speaking string, not yet a complete piano key/course.
 * All storage is fixed-size; renderOneSample performs no allocation or locking.
 */
class StiffString
{
public:
    static constexpr std::size_t nodeCount = 129;

    struct Parameters
    {
        double lengthMetres = 1.0;
        double tensionNewtons = 700.0;
        double linearDensityKgPerMetre = 0.012;
        double bendingStiffnessNm2 = 0.00008; // E*I
        double sigma0PerSecond = 1.2;
        double sigma1MetresSquaredPerSecond = 0.00002;
        double hammerMassKg = 0.008;
        double feltStiffness = 2.0e8;
        double feltExponent = 2.5;
        // Stulov model-II hereditary approximation: relaxation time alpha (s).
        // Force = k * (delta^p + alpha * d(delta^p)/dt).
        double feltRelaxationSeconds = 0.00025;
        double strikePosition = 0.13; // measured from the speaking-length end
    };

    bool prepare(double sampleRate, const Parameters& parameters);
    void reset() noexcept;
    void strike(double velocityMetresPerSecond) noexcept;
    void release() noexcept;
    double renderOneSample(double bridgeReactionForceNewtons = 0.0) noexcept;
    // Coupled form: update the bridge at the string solver's internal substep rate.
    double renderOneSample(PassiveStringBridge& bridge) noexcept;
    double lastBridgeForceAverageNewtons() const noexcept { return lastBridgeForceAverage; }
    double bridgePickupDisplacementMetres() const noexcept;
    double bridgePickupVelocityMetresPerSecond() const noexcept;

    bool isPrepared() const noexcept { return prepared; }
    double stabilityMargin() const noexcept { return 1.0 - lambdaSquared - 4.0 * muSquared; }
    double lastHammerForceNewtons() const noexcept { return lastHammerForce; }
    std::size_t activeSpatialNodes() const noexcept { return activeNodeCount; }
    int internalSubsteps() const noexcept { return substeps; }

private:
    double interpolatePickup(const double* values) const noexcept;
    double interpolateHammer(const double* values) const noexcept;
    void advanceString(double hammerForceNewtons, double bridgeReactionForceNewtons) noexcept;
    double renderOneSampleImpl(double fixedBridgeReactionForceNewtons,
                               PassiveStringBridge* bridge) noexcept;

    Parameters p {};
    std::array<double, nodeCount> bufferA {}, bufferB {}, bufferC {};
    double* previous = nullptr;
    double* current = nullptr;
    double* next = nullptr;
    std::array<double, nodeCount> hammerWeights {};
    std::array<double, nodeCount> bridgeWeights {};
    std::array<double, nodeCount> tridiagonalUpperNormal {};
    std::array<double, nodeCount> tridiagonalUpperReleased {};
    std::array<double, nodeCount> tridiagonalInverseNormal {};
    std::array<double, nodeCount> tridiagonalInverseReleased {};
    std::array<double, nodeCount> tridiagonalRhs {};
    double sampleRate = 44100.0;
    double internalSampleRate = 44100.0;
    double dt = 1.0 / 44100.0;
    double dx = 1.0 / static_cast<double>(nodeCount - 1);
    std::size_t activeNodeCount = nodeCount;
    std::size_t lastInteriorIndex = nodeCount - 2;
    std::size_t pickupLeft = 0, pickupRight = 1;
    std::size_t hammerLeft = 0, hammerRight = 1;
    double pickupFraction = 0.0, hammerFraction = 0.0;
    int substeps = 1;
    double lambdaSquared = 0.0;
    double muSquared = 0.0;
    double sigma0dt = 0.0;
    double sigma1Coefficient = 0.0;
    double tridiagonalOffDiagonal = 0.0;
    double inverseNodalMass = 0.0;
    double dtSquared = 0.0;
    double hammerPosition = 0.0;
    double hammerVelocity = 0.0;
    double lastHammerForce = 0.0;
    double lastBridgeForceAverage = 0.0;
    bool hammerActive = false;
    bool released = false;
    bool prepared = false;
};
} // namespace gameand::physics
