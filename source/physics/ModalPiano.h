#pragma once

#include <array>
#include <cstddef>

namespace gameand::physics
{
// Reduced-order, sample-free piano model. String modes are analytic stiff-string
// eigenmodes; a momentum-conserving impact excites them. Their endpoint shear/
// tension force drives one shared reduced soundboard modal bank.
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
        double strikeVelocity = 2.0;
        double strikePosition = 0.13;
        double hammerWidthMetres = 0.008;
        double restitution = 0.12;
        double sigma0PerSecond = 0.45;
        double sigma1Seconds = 1.2e-7;
    };

    bool prepare(const Parameters& parameters) noexcept;
    void reset() noexcept;
    void strike(double velocityMetresPerSecond) noexcept;
    double renderBridgeForce() noexcept;
    double fundamentalHz() const noexcept { return p.fundamentalHz; }
    double modalFrequency(std::size_t index) const noexcept;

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
    double effectiveHammerMass = 0.0;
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
