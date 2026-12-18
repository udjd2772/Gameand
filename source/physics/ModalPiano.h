#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace gameand::physics
{
class ModalString
{
public:
    static constexpr std::size_t modeCount = 48;
    struct Parameters
    {
        double sampleRate = 48000.0;
        double lengthMetres = 1.0;
        double fundamentalHz = 220.0;
        double inharmonicity = 0.0002;
        double tensionNewtons = 700.0;
        // Axial EA of the string; transverse motion adds geometric tension.
        double axialRigidityNewtons = 1.0e5;
        double linearDensityKgPerMetre = 0.01;
        double hammerMassKg = 0.008;
        double strikePosition = 0.13;
        double hammerWidthMetres = 0.008;
        double feltStiffnessNPerM15 = 500000.0;
        double feltDampingNsPerM15 = 12.0;
        double sigma0PerSecond = 0.45;
        double sigma1Seconds = 1.2e-7;
        double damperLossPerSecond = 2.0;
    };

    bool prepare(const Parameters& parameters) noexcept;
    void reset() noexcept;
    void strike(double velocityMetresPerSecond) noexcept;
    double renderBridgeForce() noexcept;
    double fundamentalHz() const noexcept { return p.fundamentalHz; }
    double modalFrequency(std::size_t index) const noexcept;
    bool hammerContactActive() const noexcept { return hammerActive; }
    std::size_t hammerContactSamples() const noexcept { return contactSamples; }
    double maximumHammerCompressionMetres() const noexcept { return maximumCompression; }
    double lastGeometricTensionIncrementNewtons() const noexcept { return geometricTensionIncrement; }
    bool setDamperPedalPosition(double normalizedPosition) noexcept;
    double damperPedalPosition() const noexcept { return damperPedal; }

private:
    struct Mode
    {
        double frequency = 0.0;
        double omega = 0.0;
        double internalSigma = 0.0;
        double damperSigma = 0.0;
        double recurrence = 0.0;
        double radiusSquared = 0.0;
        double previous = 0.0;
        double current = 0.0;
        double bridgeForcePerMetre = 0.0;
        double strikeShape = 0.0;
        double modalMass = 0.0;
        double waveNumberSquared = 0.0;
    };
    Parameters p {};
    std::array<Mode, modeCount> modes {};
    double hammerDisplacement = 0.0;
    double hammerVelocity = 0.0;
    double maximumCompression = 0.0;
    double geometricTensionIncrement = 0.0;
    std::size_t contactSamples = 0;
    bool hammerActive = false;
    double damperPedal = 0.0;
    bool prepared = false;
    void updateModeDamping() noexcept;
};

class Soundboard
{
public:
    static constexpr std::size_t modeCount = 1083;
    static constexpr std::size_t bridgeZoneCount = 8;
    struct Mobility
    {
        double conductanceSecondsPerKg = 0.0;
        double susceptanceSecondsPerKg = 0.0;
    };
    struct RadiationTransfer
    {
        double real = 0.0;
        double imag = 0.0;
    };
    bool prepare(double sampleRate) noexcept;
    void reset() noexcept;
    // Each note applies force at its own position along the bridge.
    void addBridgeForce(double bridgeForceNewtons, double normalizedKeyPosition) noexcept;
    double bridgeDisplacementAt(double normalizedKeyPosition) const noexcept;
    double bridgeVelocityAt(double normalizedKeyPosition) const noexcept;
    double render() noexcept;
    // Continuous-time mechanical-energy proxy using backward-difference velocity.
    // Retained for compatibility; it is not invariant under the discrete recurrence.
    double modalEnergyDiagnosticJoules() const noexcept;
    // Positive quadratic storage associated with the exact homogeneous
    // second-order recurrence. In unforced decay it contracts by the modal
    // radius squared on every sample; this is not a complete forced-system
    // work ledger and must not be mistaken for calibrated acoustic energy.
    double modalDiscreteStorageDiagnosticJoules() const noexcept;
    // Cumulative exact recurrence balance since prepare/reset. Input work is
    // the net forced-storage increment in the discrete recurrence (not a
    // continuous-time force/velocity quadrature); dissipation is the exact
    // homogeneous contraction term. Their difference closes the state ledger.
    double modalDiscreteInputWorkDiagnosticJoules() const noexcept
    {
        return modalDiscreteInputWorkJoules;
    }
    // Exact discrete input-work contribution assigned to each bridge zone.
    // Cross-zone quadratic forcing terms are apportioned by u_zone * u_total,
    // so summing all eight zones reproduces the aggregate recurrence ledger.
    double modalDiscreteInputWorkAtBridgeZoneDiagnosticJoules(
        std::size_t zone) const noexcept
    {
        return zone < bridgeZoneCount
            ? modalDiscreteInputWorkByBridgeZoneJoules[zone] : 0.0;
    }
    // Last rendered sample's exact discrete work attributed to one force zone.
    double modalDiscreteInputWorkLastSampleAtBridgeZoneJoules(
        std::size_t zone) const noexcept
    {
        return zone < bridgeZoneCount
            ? lastSampleInputWorkByBridgeZoneJoules[zone] : 0.0;
    }
    // Discrete port velocity conjugate to the sample-held zone force:
    // F_zone * v_discrete * dt equals that zone's exact recurrence work.
    // This is a discrete-gradient diagnostic, not an instantaneous velocity.
    double modalDiscretePortVelocityAtBridgeZoneMetresPerSecond(
        std::size_t zone) const noexcept
    {
        return zone < bridgeZoneCount
            ? lastSampleDiscretePortVelocity[zone] : 0.0;
    }
    // Exact affine map for the recurrence's force-conjugate port velocity:
    // v_discrete = offset + compliance * F_zone. The compliance matrix is
    // constant after prepare(); the last-sample offset is diagnostic-ledger
    // data, while the next-sample offset below is refreshed for requested
    // bridge ports on every render. This is not instantaneous board velocity.
    double modalDiscretePortVelocityOffsetAtBridgeZoneMetresPerSecond(
        std::size_t zone) const noexcept
    {
        return zone < bridgeZoneCount
            ? lastSampleDiscretePortVelocityOffset[zone] : 0.0;
    }
    // Offset for the next recurrence step, evaluated from the state produced
    // by the most recent render. Unlike the last-sample offset above, this is
    // the correct affine intercept to use before submitting the next force.
    double modalDiscretePortVelocityOffsetForNextSampleAtBridgeZoneMetresPerSecond(
        std::size_t zone) const noexcept
    {
        return zone < bridgeZoneCount
            ? nextSampleDiscretePortVelocityOffset[zone] : 0.0;
    }
    double modalDiscretePortVelocityComplianceAtBridgeZones(
        std::size_t rowZone, std::size_t columnZone) const noexcept
    {
        return rowZone < bridgeZoneCount && columnZone < bridgeZoneCount
            ? discretePortVelocityCompliance[rowZone][columnZone] : 0.0;
    }
    // Midpoint bridge displacement for the next board step is affine in
    // the eight zone forces: q_mid = offset + compliance * F. This is the
    // displacement conjugate to a sample-level spring-force update.
    double modalMidpointDisplacementOffsetForNextSampleAtBridgeZone(
        std::size_t zone) const noexcept
    {
        return zone < bridgeZoneCount
            ? nextSampleMidpointDisplacementOffset[zone] : 0.0;
    }
    double modalMidpointDisplacementComplianceAtBridgeZones(
        std::size_t rowZone, std::size_t columnZone) const noexcept
    {
        return rowZone < bridgeZoneCount && columnZone < bridgeZoneCount
            ? midpointDisplacementCompliance[rowZone][columnZone] : 0.0;
    }
    double modalBridgeForceLastSampleAtBridgeZoneNewtons(
        std::size_t zone) const noexcept
    {
        return zone < bridgeZoneCount ? lastSampleBridgeForceByZoneNewtons[zone] : 0.0;
    }
    double modalDiscreteDissipationDiagnosticJoules() const noexcept
    {
        return modalDiscreteDissipationJoules;
    }
    // Expensive full-bank accounting is opt-in so normal audio rendering
    // does not pay for diagnostic-only per-mode energy calculations.
    void setDiscreteEnergyLedgerEnabled(bool enabled) noexcept;
    // Request the exact next-sample affine port map for one bridge zone.
    // Also requests the geometric bridge projection needed by that map.
    // The request is consumed by the next render() call.
    void requestDiscretePortAffineMapAtBridgeZone(std::size_t zone) const noexcept;
    double modalFrequency(std::size_t index) const noexcept;
    double modeShapeAt(std::size_t index, double normalizedX, double normalizedY) const noexcept;
    std::size_t activeModeCount() const noexcept { return activeModes; }
    Mobility mobilityAt(double normalizedX, double normalizedY, double frequencyHz) const noexcept;
    RadiationTransfer radiationTransferForMode(std::size_t index) const noexcept;
    double modalLossFactor(std::size_t index) const noexcept;
    double modalMassKg(std::size_t index) const noexcept;
    double modalT60Seconds(std::size_t index) const noexcept;
    // Kept for deterministic single-force tests and simple callers.
    double render(double bridgeForceNewtons) noexcept;

private:
    struct Mode
    {
        double frequency = 0.0;
        double modalMass = 1.0;
        double lossFactor = 0.0;
        double radiationWeightReal = 0.0;
        double radiationWeightImag = 0.0;
        double angularFrequency = 0.0;
        double shapeScaleX = 1.0;
        double shapeScaleY = 1.0;
        unsigned int bridgeModeX = 1;
        unsigned int bridgeModeY = 1;
    };
    struct Storage
    {
        std::array<Mode, modeCount> modes {};
        // Structure-of-arrays storage keeps the 1,083 independent FP64 modal
        // recurrences contiguous so MSVC can vectorize the board update.
        std::array<double, modeCount> recurrence {}, radiusSquared {}, previous {}, current {};
        std::array<double, modeCount> forceToDisplacementScale {};
        std::array<double, modeCount> radiationVelocityScale {}, radiationDisplacementScale {};
        // Zone-major contiguous transfer rows make each requested bridge-port
        // projection a vectorizable reduction over modes.
        std::array<std::array<double, modeCount>, bridgeZoneCount> bridgeZoneShapesByZone {};
        // Per-sample modal input is assembled with contiguous zone-row SAXPY
        // passes, then consumed by the modal recurrence as one contiguous vector.
        // Scratch is allocated with Storage in prepare(), never on the audio thread.
        std::array<double, modeCount> modalForceByMode {};
    };
    // The modal bank is large; keep it off the audio/plugin object's stack.
    // Allocate only during prepare(), never from the render callback.
    std::unique_ptr<Storage> storage;
    std::array<double, bridgeZoneCount> pendingZoneForces {};
    std::array<double, bridgeZoneCount> bridgeZoneDisplacement {};
    std::array<double, bridgeZoneCount> bridgeZoneVelocity {};
    // Zones queried by active courses before the next shared-board render.
    // This lets the reciprocal port include every retained board mode while
    // evaluating only the spatial ports that are actually connected.
    mutable std::uint8_t requestedBridgePortMask = 0;
    mutable std::uint8_t requestedDiscreteAffinePortMask = 0;
    std::uint8_t projectedBridgePortMask = 0;
    // Bit mask of bridge-force zones with a nonzero accumulated load for
    // the next modal update; avoids multiplying eight zero-force rows.
    std::uint8_t pendingBridgeForceMask = 0;
    std::size_t activeModes = 0;
    double modalDiscreteInputWorkJoules = 0.0;
    std::array<double, bridgeZoneCount> modalDiscreteInputWorkByBridgeZoneJoules {};
    std::array<double, bridgeZoneCount> lastSampleInputWorkByBridgeZoneJoules {};
    std::array<double, bridgeZoneCount> lastSampleBridgeForceByZoneNewtons {};
    std::array<double, bridgeZoneCount> lastSampleDiscretePortVelocity {};
    std::array<double, bridgeZoneCount> lastSampleDiscretePortVelocityOffset {};
    std::array<double, bridgeZoneCount> nextSampleDiscretePortVelocityOffset {};
    std::array<double, bridgeZoneCount> nextSampleMidpointDisplacementOffset {};
    std::array<std::array<double, bridgeZoneCount>, bridgeZoneCount>
        discretePortVelocityCompliance {}, midpointDisplacementCompliance {};
    std::array<double, modeCount> discretePortVelocityOffsetScale {};
    double modalDiscreteDissipationJoules = 0.0;
    bool discreteEnergyLedgerEnabled = false;
    double sampleRate = 48000.0;
    bool prepared = false;
};
} // namespace gameand::physics
