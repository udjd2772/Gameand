#include "ModalPiano.h"

#include <algorithm>
#include <cmath>

namespace gameand::physics
{
namespace
{
constexpr double pi = 3.1415926535897932384626433832795;
constexpr double twoPi = 2.0 * pi;
}

bool ModalString::prepare(const Parameters& parameters) noexcept
{
    prepared = false;
    const auto finite = [](double x) { return std::isfinite(x); };
    if (!finite(parameters.sampleRate) || parameters.sampleRate < 22050.0
        || parameters.sampleRate > 192000.0
        || !finite(parameters.lengthMetres) || parameters.lengthMetres <= 0.05
        || !finite(parameters.fundamentalHz) || parameters.fundamentalHz <= 10.0
        || parameters.fundamentalHz >= parameters.sampleRate * 0.45
        || !finite(parameters.inharmonicity) || parameters.inharmonicity < 0.0
        || parameters.inharmonicity > 0.02
        || !finite(parameters.tensionNewtons) || parameters.tensionNewtons <= 0.0
        || !finite(parameters.linearDensityKgPerMetre) || parameters.linearDensityKgPerMetre <= 0.0
        || !finite(parameters.hammerMassKg) || parameters.hammerMassKg <= 0.0
        || !finite(parameters.strikePosition) || parameters.strikePosition <= 0.0
        || parameters.strikePosition >= 1.0
        || !finite(parameters.hammerWidthMetres) || parameters.hammerWidthMetres <= 0.0
        || !finite(parameters.feltStiffnessNPerM15) || parameters.feltStiffnessNPerM15 <= 0.0
        || !finite(parameters.feltDampingNsPerM15) || parameters.feltDampingNsPerM15 < 0.0
        || !finite(parameters.sigma0PerSecond) || parameters.sigma0PerSecond < 0.0
        || !finite(parameters.sigma1Seconds) || parameters.sigma1Seconds < 0.0)
        return false;

    p = parameters;
    const auto modalMass = p.linearDensityKgPerMetre * p.lengthMetres * 0.5;
    const auto x = p.strikePosition * p.lengthMetres;
    const auto ei = p.inharmonicity * p.tensionNewtons * p.lengthMetres * p.lengthMetres
                  / (pi * pi);

    for (std::size_t i = 0; i < modeCount; ++i)
    {
        auto& mode = modes[i];
        const auto n = static_cast<double>(i + 1);
        const auto n2 = n * n;
        const auto omega = twoPi * p.fundamentalHz * n
                         * std::sqrt((1.0 + p.inharmonicity * n2)
                                    / (1.0 + p.inharmonicity));
        mode.frequency = omega / twoPi;
        const auto sigma = p.sigma0PerSecond + p.sigma1Seconds * omega * omega;
        const auto dampedOmega = std::sqrt(std::max(0.0, omega * omega - sigma * sigma));
        const auto radius = std::exp(-sigma / p.sampleRate);
        mode.recurrence = 2.0 * radius * std::cos(dampedOmega / p.sampleRate);
        mode.radiusSquared = radius * radius;
        mode.previous = mode.current = 0.0;
        mode.modalMass = modalMass;

        const auto k = n * pi / p.lengthMetres;
        const auto shapeAtStrike = std::sin(k * x);
        const auto spatialAperture = std::exp(-0.5 * k * k
            * p.hammerWidthMetres * p.hammerWidthMetres);
        mode.strikeShape = shapeAtStrike * spatialAperture;
        const auto sign = (static_cast<int>(i) % 2 == 0) ? -1.0 : 1.0;
        mode.bridgeForcePerMetre = sign * (p.tensionNewtons * k + ei * k * k * k);
    }

    reset();
    prepared = true;
    return true;
}

void ModalString::reset() noexcept
{
    for (auto& mode : modes)
        mode.previous = mode.current = 0.0;
    hammerDisplacement = 0.0;
    hammerVelocity = 0.0;
    maximumCompression = 0.0;
    contactSamples = 0;
    hammerActive = false;
}

void ModalString::strike(double velocityMetresPerSecond) noexcept
{
    if (!prepared || !std::isfinite(velocityMetresPerSecond)
        || velocityMetresPerSecond <= 0.0)
        return;

    for (auto& mode : modes)
        mode.previous = mode.current = 0.0;
    hammerDisplacement = 0.0;
    hammerVelocity = std::clamp(velocityMetresPerSecond, 0.01, 8.0);
    maximumCompression = 0.0;
    contactSamples = 0;
    hammerActive = true;
}

double ModalString::renderBridgeForce() noexcept
{
    if (!prepared)
        return 0.0;

    const auto dt = 1.0 / p.sampleRate;
    const auto dt2 = dt * dt;
    double displacementAtStrike = 0.0;
    double velocityAtStrike = 0.0;
    for (const auto& mode : modes)
    {
        displacementAtStrike += mode.current * mode.strikeShape;
        velocityAtStrike += (mode.current - mode.previous) * mode.strikeShape / dt;
    }

    double contactForce = 0.0;
    if (hammerActive)
    {
        // Predict the hammer position, then evaluate unilateral felt compression.
        const auto predictedHammerPosition = hammerDisplacement + hammerVelocity * dt;
        const auto compression = predictedHammerPosition - displacementAtStrike;
        if (compression > 0.0)
        {
            maximumCompression = std::max(maximumCompression, compression);
            const auto rootCompression = std::sqrt(compression);
            const auto relativeVelocity = hammerVelocity - velocityAtStrike;
            const auto elasticForce = p.feltStiffnessNPerM15
                                    * compression * rootCompression;
            const auto dissipativeForce = p.feltDampingNsPerM15
                                        * rootCompression * relativeVelocity;
            contactForce = std::max(0.0, elasticForce + dissipativeForce);
            hammerVelocity -= contactForce * dt / p.hammerMassKg;
            hammerDisplacement = predictedHammerPosition;
            ++contactSamples;
        }
        else
        {
            hammerDisplacement = predictedHammerPosition;
            hammerActive = false;
            hammerVelocity = 0.0;
        }
    }

    double bridgeForce = 0.0;
    for (auto& mode : modes)
    {
        // The finite-duration contact force excites each mode according to its
        // shape at the hammer point; the hammer receives the equal/opposite force.
        const auto modalAcceleration = contactForce * mode.strikeShape / mode.modalMass;
        const auto next = mode.recurrence * mode.current
                        - mode.radiusSquared * mode.previous
                        + modalAcceleration * dt2;
        mode.previous = mode.current;
        mode.current = next;
        bridgeForce += mode.bridgeForcePerMetre * mode.current;
    }
    return std::isfinite(bridgeForce) ? bridgeForce : 0.0;
}

double ModalString::modalFrequency(std::size_t index) const noexcept
{
    return index < modeCount ? modes[index].frequency : 0.0;
}

bool Soundboard::prepare(double newSampleRate) noexcept
{
    prepared = false;
    if (!std::isfinite(newSampleRate) || newSampleRate < 22050.0 || newSampleRate > 192000.0)
        return false;

    // Reduced modal approximation. Values remain provisional until fitted to
    // measured bridge mobility and soundboard radiation data.
    constexpr std::array<double, modeCount> frequencies {
        92.0, 137.0, 196.0, 268.0, 351.0, 455.0,
        578.0, 724.0, 895.0, 1092.0, 1325.0, 1590.0
    };
    constexpr std::array<double, modeCount> decayRates {
        2.8, 3.1, 3.5, 4.0, 4.6, 5.2,
        5.8, 6.4, 7.1, 7.8, 8.6, 9.4
    };
    constexpr std::array<double, modeCount> coupling {
        0.18, 0.24, 0.31, 0.38, 0.44, 0.49,
        0.52, 0.50, 0.46, 0.40, 0.33, 0.26
    };
    constexpr std::array<double, modeCount> radiation {
        0.12, 0.16, 0.21, 0.27, 0.34, 0.42,
        0.50, 0.57, 0.63, 0.68, 0.72, 0.75
    };

    sampleRate = newSampleRate;
    const auto dt = 1.0 / sampleRate;
    for (std::size_t i = 0; i < modeCount; ++i)
    {
        auto& mode = modes[i];
        const auto omega = twoPi * frequencies[i];
        const auto sigma = decayRates[i];
        const auto radius = std::exp(-sigma * dt);
        const auto dampedOmega = std::sqrt(std::max(0.0, omega * omega - sigma * sigma));
        mode.recurrence = 2.0 * radius * std::cos(dampedOmega * dt);
        mode.radiusSquared = radius * radius;
        mode.previous = mode.current = 0.0;
        mode.modalMass = 0.7 + 0.08 * static_cast<double>(i);
        mode.forceCoupling = coupling[i];
        mode.radiationWeight = radiation[i];
    }
    prepared = true;
    return true;
}

void Soundboard::reset() noexcept
{
    for (auto& mode : modes)
        mode.previous = mode.current = 0.0;
}

double Soundboard::render(double bridgeForceNewtons) noexcept
{
    if (!prepared || !std::isfinite(bridgeForceNewtons))
        return 0.0;

    const auto dt2 = 1.0 / (sampleRate * sampleRate);
    double radiatedVelocity = 0.0;
    for (auto& mode : modes)
    {
        const auto next = mode.recurrence * mode.current
                        - mode.radiusSquared * mode.previous
                        + bridgeForceNewtons * mode.forceCoupling * dt2 / mode.modalMass;
        mode.previous = mode.current;
        mode.current = next;
        radiatedVelocity += (mode.current - mode.previous) * sampleRate
                          * mode.radiationWeight;
    }
    return std::isfinite(radiatedVelocity) ? radiatedVelocity : 0.0;
}
} // namespace gameand::physics
