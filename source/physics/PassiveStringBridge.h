#pragma once

namespace gameand::physics
{
// One passive bridge mode coupled bidirectionally to a string pickup coordinate.
// This is a mechanical test model, not a calibrated soundboard or piano bridge.
class PassiveStringBridge
{
public:
    struct Parameters
    {
        double sampleRate = 48000.0;
        double modalMassKg = 0.2;
        double angularFrequency = 2.0 * 3.14159265358979323846 * 180.0;
        double couplingStiffnessNPerM = 1000.0;
        double couplingDampingNsPerM = 0.2;
        double lossPerSecond = 0.5;
    };

    bool prepare(const Parameters& parameters) noexcept;
    void reset() noexcept;
    double reactionForce(double stringDisplacementMetres,
                         double stringVelocityMetresPerSecond) noexcept;
    double reactionForce(double stringDisplacementMetres,
                         double stringVelocityMetresPerSecond,
                         double timeStepSeconds) noexcept;
    double bridgeVelocityMetresPerSecond() const noexcept { return bridgeVelocity; }
    // Force exerted by the string on this bridge mode (N); suitable as the
    // bridge-side load for a downstream soundboard model.
    double forceOnBridgeNewtons() const noexcept { return lastCouplingForce; }
    double storedBridgeEnergyJoules() const noexcept;
    bool isPrepared() const noexcept { return prepared; }

private:
    Parameters p {};
    double bridgeDisplacement = 0.0;
    double bridgeVelocity = 0.0;
    double lastCouplingForce = 0.0;
    double lastStringDisplacement = 0.0;
    bool prepared = false;
};
} // namespace gameand::physics
