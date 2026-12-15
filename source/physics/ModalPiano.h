#pragma once

#include <array>
#include <cstddef>

namespace gameand::physics
{
// Sample-free reduced piano model: stiff-string modes, a nonlinear finite-time
// felt/hammer contact, bridge-force transfer, and a shared soundboard modal bank.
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
        double linearDensityKgPerMetre = 0.01;
        double hammerMassKg = 0.008;
        double strikePosition = 0.13;
        double hammerWidthMetres = 0.008;
        // Felt contact law: F = k * compression^1.5 + c * sqrt(compression) * relativeVelocity.
        double feltStiffnessNPerM15 = 500000.0;
        double feltDampingNsPerM15 = 12.0;
        double sigma0PerSecond = 0.45;
        double sigma1Seconds = 1.2e-7;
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

private:
    struct Mode
    {
        double frequency = 0.0;
        double recurrence = 0.0;
        double radiusSquared = 0.0;
        double previous = 0.0;
        double current = 0.0;
        double bridgeForcePerMetre = 0.0;
        double strikeShape = 0.0;
        double modalMass = 0.0;
    };

    Parameters p {};
    std::array<Mode, modeCount> modes {};
    double hammerDisplacement = 0.0;
    double hammerVelocity = 0.0;
    double maximumCompression = 0.0;
    std::size_t contactSamples = 0;
    bool hammerActive = false;
    bool prepared = false;
};

class Soundboard
{
public:
    static constexpr std::size_t modeCount = 12;
    bool prepare(double sampleRate) noexcept;
    void reset() noexcept;
    double render(double bridgeForceNewtons) noexcept;

private:
    struct Mode
    {
        double recurrence = 0.0;
        double radiusSquared = 0.0;
        double previous = 0.0;
        double current = 0.0;
        double forceCoupling = 0.0;
        double radiationWeight = 0.0;
        double modalMass = 1.0;
    };
    std::array<Mode, modeCount> modes {};
    double sampleRate = 48000.0;
    bool prepared = false;
};
} // namespace gameand::physics
