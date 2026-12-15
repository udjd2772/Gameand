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
        // Do not let modes above the audio Nyquist region fold back as metallic
        // aliases. Their contribution is physically unresolved at this rate.
        if (mode.frequency >= p.sampleRate * 0.45)
        {
            mode.strikeShape = 0.0;
            mode.bridgeForcePerMetre = 0.0;
        }
        else
        {
            mode.strikeShape = shapeAtStrike * spatialAperture;
            const auto sign = (static_cast<int>(i) % 2 == 0) ? -1.0 : 1.0;
            mode.bridgeForcePerMetre = sign * (p.tensionNewtons * k + ei * k * k * k);
        }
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

    // A rib-stiffened, simply-supported rectangular plate is used as a first
    // spatially distributed soundboard approximation. Dimensions/material
    // values and the rib-stiffness multiplier are provisional, not fitted data.
    constexpr double length = 1.65;
    constexpr double width = 1.05;
    constexpr double thickness = 0.010;
    constexpr double youngsModulus = 12.0e9;
    constexpr double poissonRatio = 0.25;
    constexpr double density = 450.0;
    constexpr double ribStiffnessMultiplier = 2.25;
    constexpr std::array<std::array<unsigned int, 2>, modeCount> modeNumbers {{
        {{1, 1}}, {{2, 1}}, {{1, 2}}, {{3, 1}},
        {{2, 2}}, {{1, 3}}, {{4, 1}}, {{3, 2}},
        {{2, 3}}, {{5, 1}}, {{4, 2}}, {{1, 4}}
    }};

    const auto rigidity = youngsModulus * thickness * thickness * thickness
        / (12.0 * (1.0 - poissonRatio * poissonRatio)) * ribStiffnessMultiplier;
    const auto arealMass = density * thickness;
    const auto waveCoefficient = std::sqrt(rigidity / arealMass);
    const auto modalMass = arealMass * length * width * 0.25;

    sampleRate = newSampleRate;
    const auto dt = 1.0 / sampleRate;
    for (std::size_t i = 0; i < modeCount; ++i)
    {
        auto& mode = modes[i];
        const auto m = modeNumbers[i][0];
        const auto n = modeNumbers[i][1];
        const auto spatialK2 = (static_cast<double>(m) / length)
                                * (static_cast<double>(m) / length)
                             + (static_cast<double>(n) / width)
                                * (static_cast<double>(n) / width);
        const auto omega = pi * pi * waveCoefficient * spatialK2;
        mode.frequency = omega / twoPi;
        mode.bridgeModeX = m;
        mode.bridgeModeY = n;
        mode.modalMass = modalMass;

        // Modal Q increases moderately with frequency; these are explicit
        // provisional losses pending measured bridge/soundboard mobility data.
        const auto q = 32.0 + std::min(28.0, mode.frequency * 0.035);
        const auto sigma = pi * mode.frequency / q;
        const auto radius = std::exp(-sigma * dt);
        const auto dampedOmega = std::sqrt(std::max(0.0, omega * omega - sigma * sigma));
        mode.recurrence = 2.0 * radius * std::cos(dampedOmega * dt);
        mode.radiusSquared = radius * radius;
        mode.previous = mode.current = 0.0;

        // Exact spatial integral of the simply-supported mode shape (m^2).
        // Even modes have zero monopole volume displacement and therefore do
        // not contribute to this far-field monopole term.
        const auto mn = static_cast<double>(m * n);
        mode.radiationAreaIntegral = ((m % 2U) != 0U && (n % 2U) != 0U)
            ? 4.0 * length * width / (mn * pi * pi)
            : 0.0;
    }

    pendingModalForces.fill(0.0);
    prepared = true;
    return true;
}

void Soundboard::reset() noexcept
{
    for (auto& mode : modes)
        mode.previous = mode.current = 0.0;
    pendingModalForces.fill(0.0);
}

void Soundboard::addBridgeForce(double bridgeForceNewtons,
                                double normalizedKeyPosition) noexcept
{
    if (!prepared || !std::isfinite(bridgeForceNewtons)
        || !std::isfinite(normalizedKeyPosition))
        return;

    constexpr double length = 1.65;
    constexpr double width = 1.05;
    const auto keyPosition = std::clamp(normalizedKeyPosition, 0.0, 1.0);
    const auto bridgeX = (0.10 + 0.80 * keyPosition) * length;
    const auto bridgeY = 0.12 * width;

    for (std::size_t i = 0; i < modeCount; ++i)
    {
        const auto& mode = modes[i];
        const auto shape = std::sin(pi * static_cast<double>(mode.bridgeModeX)
                                    * bridgeX / length)
                         * std::sin(pi * static_cast<double>(mode.bridgeModeY)
                                    * bridgeY / width);
        pendingModalForces[i] += bridgeForceNewtons * shape;
    }
}

double Soundboard::render() noexcept
{
    if (!prepared)
        return 0.0;

    const auto dt = 1.0 / sampleRate;
    const auto dt2 = dt * dt;
    constexpr double airDensityKgPerCubicMetre = 1.20;
    constexpr double referenceMicrophoneDistanceMetres = 1.0;
    const auto farFieldPressureFactor = airDensityKgPerCubicMetre
        / (4.0 * pi * referenceMicrophoneDistanceMetres);
    double radiatedPressurePascals = 0.0;
    for (std::size_t i = 0; i < modeCount; ++i)
    {
        auto& mode = modes[i];
        const auto modalAcceleration = pendingModalForces[i] / mode.modalMass;
        const auto next = mode.recurrence * mode.current
                        - mode.radiusSquared * mode.previous
                        + modalAcceleration * dt2;
        // The far-field monopole pressure is rho/(4*pi*r) times the time
        // derivative of soundboard volume velocity. The mode's exact area
        // integral converts modal acceleration (m/s^2) to volume acceleration
        // (m^3/s^2), yielding pressure in pascals rather than an arbitrary
        // dimensionless/velocity output.
        const auto modalAccelerationFromState =
            (next - 2.0 * mode.current + mode.previous) / dt2;
        radiatedPressurePascals += farFieldPressureFactor
            * mode.radiationAreaIntegral * modalAccelerationFromState;
        mode.previous = mode.current;
        mode.current = next;
        pendingModalForces[i] = 0.0;
    }
    return std::isfinite(radiatedPressurePascals) ? radiatedPressurePascals : 0.0;
}

double Soundboard::modalFrequency(std::size_t index) const noexcept
{
    return index < modeCount ? modes[index].frequency : 0.0;
}

double Soundboard::render(double bridgeForceNewtons) noexcept
{
    addBridgeForce(bridgeForceNewtons, 0.5);
    return render();
}
} // namespace gameand::physics
