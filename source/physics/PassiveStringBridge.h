#pragma once

namespace gameand::physics
{
// Passive two-degree-of-freedom reduction of one string mode coupled to one
// bridge mode. The coupling spring/damper acts with equal and opposite forces;
// it is deliberately a mechanics primitive, not an audio oscillator or a
// calibrated piano bridge. Parameters must come from a documented fit before
// this element is connected to the instrument output.
class PassiveStringBridge
{
public:
    struct Parameters
    {
        double sampleRate = 48000.0;
        double stringModalMassKg = 0.01;
        double stringAngularFrequency = 2.0 * 3.14159265358979323846 * 220.0;
        double bridgeModalMassKg = 0.2;
        double bridgeAngularFrequency = 2.0 * 3.14159265358979323846 * 180.0;
        double couplingStiffnessNPerM = 1000.0;
        double couplingDampingNsPerM = 0.0;
        double stringLossPerSecond = 0.0;
        double bridgeLossPerSecond = 0.0;
    };

    bool prepare(const Parameters& parameters) noexcept;
    void reset() noexcept;

    // Force is applied to the string modal coordinate in newtons.
    // Returns bridge modal velocity in metres/second.
    double renderOneSample(double stringExcitationForceNewtons = 0.0) noexcept;

    double storedEnergyJoules() const noexcept;
    double stringDisplacementMetres() const noexcept { return stringDisplacement; }
    double bridgeDisplacementMetres() const noexcept { return bridgeDisplacement; }
    double bridgeVelocityMetresPerSecond() const noexcept { return bridgeVelocity; }

private:
    Parameters p {};
    double stringDisplacement = 0.0;
    double stringVelocity = 0.0;
    double bridgeDisplacement = 0.0;
    double bridgeVelocity = 0.0;
    bool prepared = false;
};
} // namespace gameand::physics
