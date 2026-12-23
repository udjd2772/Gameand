#pragma once

#include "CoupledOrthotropicPlateSoundboard.h"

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
    // The production soundboard now uses the full coupled 2-D orthotropic
    // plate eigenbasis. This is a configured mode budget, not a legacy
    // separated-beam bank.
    static constexpr std::size_t modeCount = 48;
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
// Prepare from an explicit instrument model. Geometry, material-axis field,
// edge supports, ribs, constraints and bridge ports are consumed unchanged.
bool prepare(const CoupledOrthotropicPlateSoundboard::Parameters& parameters) noexcept;
    void reset() noexcept;
    void addBridgeForce(double bridgeForceNewtons, double normalizedKeyPosition) noexcept;
    double bridgeDisplacementAt(double normalizedKeyPosition) const noexcept;
    double bridgeVelocityAt(double normalizedKeyPosition) const noexcept;
    using BridgeZoneForces = std::array<double, bridgeZoneCount>;
    struct NextSampleBridgePortStates
    {
        std::array<double, bridgeZoneCount> midpointDisplacementMetres {};
        std::array<double, bridgeZoneCount> discreteVelocityMetresPerSecond {};
    };
    struct InterpolatedNextSamplePortState
    {
        double midpointDisplacementMetres = 0.0;
        double discreteVelocityMetresPerSecond = 0.0;
    };
    static void distributeBridgeForce(BridgeZoneForces& zoneForces,
                                      double bridgeForceNewtons,
                                      double normalizedKeyPosition) noexcept;
    NextSampleBridgePortStates nextSampleBridgePortStates(
        const BridgeZoneForces& zoneForces) const noexcept;
    InterpolatedNextSamplePortState nextSamplePortStateAt(
        double normalizedKeyPosition,
        const NextSampleBridgePortStates& portStates) const noexcept;
    double nextSampleMidpointDisplacementAt(double normalizedKeyPosition,
        const BridgeZoneForces& zoneForces) const noexcept;
    double nextSampleDiscreteVelocityAt(double normalizedKeyPosition,
        const BridgeZoneForces& zoneForces) const noexcept;
    double render() noexcept;
    double modalEnergyDiagnosticJoules() const noexcept;
    double modalDiscreteStorageDiagnosticJoules() const noexcept;
    double modalDiscreteInputWorkDiagnosticJoules() const noexcept
    {
        return modalDiscreteInputWorkJoules;
    }
    double modalDiscreteInputWorkAtBridgeZoneDiagnosticJoules(
        std::size_t zone) const noexcept
    {
        return zone < bridgeZoneCount
            ? modalDiscreteInputWorkByBridgeZoneJoules[zone] : 0.0;
    }
    double modalDiscreteInputWorkLastSampleAtBridgeZoneJoules(
        std::size_t zone) const noexcept
    {
        return zone < bridgeZoneCount
            ? lastSampleInputWorkByBridgeZoneJoules[zone] : 0.0;
    }
    double modalDiscretePortVelocityAtBridgeZoneMetresPerSecond(
        std::size_t zone) const noexcept
    {
        return zone < bridgeZoneCount
            ? lastSampleDiscretePortVelocity[zone] : 0.0;
    }
    double modalDiscretePortVelocityOffsetAtBridgeZoneMetresPerSecond(
        std::size_t zone) const noexcept
    {
        return zone < bridgeZoneCount
            ? lastSampleDiscretePortVelocityOffset[zone] : 0.0;
    }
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
    void setDiscreteEnergyLedgerEnabled(bool enabled) noexcept;
    void requestDiscretePortAffineMapAtBridgeZone(std::size_t zone) const noexcept;
    double modalFrequency(std::size_t index) const noexcept;
    double modeShapeAt(std::size_t index, double normalizedX, double normalizedY) const noexcept;
    std::size_t activeModeCount() const noexcept { return activeModes; }
    Mobility mobilityAt(double normalizedX, double normalizedY, double frequencyHz) const noexcept;
    RadiationTransfer radiationTransferForMode(std::size_t index) const noexcept;
    double modalLossFactor(std::size_t index) const noexcept;
    double modalMassKg(std::size_t index) const noexcept;
    double modalT60Seconds(std::size_t index) const noexcept;
    double render(double bridgeForceNewtons) noexcept;

private:
    static double zoneCoordinate(double normalizedKeyPosition) noexcept;
    void updateNextSampleAffineMaps() noexcept;

    std::unique_ptr<CoupledOrthotropicPlateSoundboard> plate;
    std::array<double, bridgeZoneCount> pendingZoneForces {};
    std::array<double, bridgeZoneCount> lastSampleBridgeForceByZoneNewtons {};
    std::array<double, bridgeZoneCount> lastSampleDiscretePortVelocity {};
    std::array<double, bridgeZoneCount> lastSampleDiscretePortVelocityOffset {};
    std::array<double, bridgeZoneCount> nextSampleDiscretePortVelocityOffset {};
    std::array<double, bridgeZoneCount> nextSampleMidpointDisplacementOffset {};
    std::array<double, bridgeZoneCount> modalDiscreteInputWorkByBridgeZoneJoules {};
    std::array<double, bridgeZoneCount> lastSampleInputWorkByBridgeZoneJoules {};
    std::array<std::array<double, bridgeZoneCount>, bridgeZoneCount>
        discretePortVelocityCompliance {}, midpointDisplacementCompliance {};
    std::size_t activeModes = 0;
    double modalDiscreteInputWorkJoules = 0.0;
    double modalDiscreteDissipationJoules = 0.0;
    double sampleRate = 48000.0;
    bool discreteEnergyLedgerEnabled = false;
    bool prepared = false;
};
} // namespace gameand::physics
