#include "ModalPiano.h"
#include "OrthotropicPlateMaterial.h"

#include <algorithm>
#include <cmath>
#include <utility>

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
        || parameters.sampleRate > 384000.0
        || !finite(parameters.lengthMetres) || parameters.lengthMetres <= 0.05
        || !finite(parameters.fundamentalHz) || parameters.fundamentalHz <= 10.0
        || parameters.fundamentalHz >= parameters.sampleRate * 0.45
        || !finite(parameters.inharmonicity) || parameters.inharmonicity < 0.0
        || parameters.inharmonicity > 0.02
        || !finite(parameters.tensionNewtons) || parameters.tensionNewtons <= 0.0
        || !finite(parameters.axialRigidityNewtons) || parameters.axialRigidityNewtons < 0.0
        || !finite(parameters.linearDensityKgPerMetre) || parameters.linearDensityKgPerMetre <= 0.0
        || !finite(parameters.hammerMassKg) || parameters.hammerMassKg <= 0.0
        || !finite(parameters.strikePosition) || parameters.strikePosition <= 0.0
        || parameters.strikePosition >= 1.0
        || !finite(parameters.hammerWidthMetres) || parameters.hammerWidthMetres <= 0.0
        || !finite(parameters.feltStiffnessNPerM15) || parameters.feltStiffnessNPerM15 <= 0.0
        || !finite(parameters.feltDampingNsPerM15) || parameters.feltDampingNsPerM15 < 0.0
        || !finite(parameters.sigma0PerSecond) || parameters.sigma0PerSecond < 0.0
        || !finite(parameters.sigma1Seconds) || parameters.sigma1Seconds < 0.0
        || !finite(parameters.damperLossPerSecond) || parameters.damperLossPerSecond < 0.0)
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
        mode.omega = omega;
        mode.internalSigma = p.sigma0PerSecond + p.sigma1Seconds * omega * omega;
        mode.damperSigma = p.damperLossPerSecond;
        mode.previous = mode.current = 0.0;
        mode.modalMass = modalMass;

        const auto k = n * pi / p.lengthMetres;
        mode.waveNumberSquared = k * k;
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

    damperPedal = 0.0;
    updateModeDamping();
    reset();
    prepared = true;
    return true;
}

void ModalString::updateModeDamping() noexcept
{
    for (auto& mode : modes)
    {
        const auto sigma = mode.internalSigma
            + mode.damperSigma * (1.0 - damperPedal);
        const auto dampedOmega = std::sqrt(std::max(0.0,
            mode.omega * mode.omega - sigma * sigma));
        const auto radius = std::exp(-sigma / p.sampleRate);
        mode.recurrence = 2.0 * radius * std::cos(dampedOmega / p.sampleRate);
        mode.radiusSquared = radius * radius;
    }
}

bool ModalString::setDamperPedalPosition(double normalizedPosition) noexcept
{
    if (!prepared || !std::isfinite(normalizedPosition)
        || normalizedPosition < 0.0 || normalizedPosition > 1.0)
        return false;
    if (normalizedPosition != damperPedal)
    {
        damperPedal = normalizedPosition;
        updateModeDamping();
    }
    return true;
}

void ModalString::reset() noexcept
{
    for (auto& mode : modes)
        mode.previous = mode.current = 0.0;
    hammerDisplacement = 0.0;
    hammerVelocity = 0.0;
    maximumCompression = 0.0;
    geometricTensionIncrement = 0.0;
    contactSamples = 0;
    damperPedal = 0.0;
    updateModeDamping();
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
            // Solve the nonlinear felt law against the hammer/string
            // effective mass instead of evaluating force from an unconstrained
            // predicted overlap. The same sample-held force updates hammer
            // and string modal coordinates, enforcing equal-and-opposite
            // contact impulse in the discrete step.
            double inverseEffectiveMass = 1.0 / p.hammerMassKg;
            for (const auto& mode : modes)
                inverseEffectiveMass += mode.strikeShape * mode.strikeShape
                    / mode.modalMass;
            const auto freeRelativeVelocity = hammerVelocity - velocityAtStrike;
            const auto freeCompression = compression;
            const auto maximumForce = freeCompression
                / (dt2 * inverseEffectiveMass);
            const auto contactLaw = [&](double force)
            {
                const auto correctedCompression = std::max(0.0,
                    freeCompression - force * dt2 * inverseEffectiveMass);
                const auto correctedRelativeVelocity = freeRelativeVelocity
                    - force * dt * inverseEffectiveMass;
                const auto root = std::sqrt(correctedCompression);
                return p.feltStiffnessNPerM15 * correctedCompression * root
                    + p.feltDampingNsPerM15 * root * correctedRelativeVelocity;
            };
            double lowerForce = 0.0;
            double upperForce = maximumForce;
            for (int iteration = 0; iteration < 32; ++iteration)
            {
                const auto candidate = 0.5 * (lowerForce + upperForce);
                if (candidate - contactLaw(candidate) > 0.0)
                    upperForce = candidate;
                else
                    lowerForce = candidate;
            }
            contactForce = 0.5 * (lowerForce + upperForce);
            hammerVelocity -= contactForce * dt / p.hammerMassKg;
            hammerDisplacement = predictedHammerPosition
                - contactForce * dt2 / p.hammerMassKg;
            ++contactSamples;
        }
        else
        {
            hammerDisplacement = predictedHammerPosition;
            hammerActive = false;
            hammerVelocity = 0.0;
        }
    }

    // Mid-plane stretching couples all transverse modes through one
    // instantaneous axial-tension increment. For sine modes,
    // integral(w_x^2 dx) = L/2 * sum(k_n^2 q_n^2), hence
    // deltaT = EA/4 * sum(k_n^2 q_n^2).
    double modalSlopeEnergy = 0.0;
    for (const auto& mode : modes)
        modalSlopeEnergy += mode.waveNumberSquared * mode.current * mode.current;
    geometricTensionIncrement = 0.25 * p.axialRigidityNewtons * modalSlopeEnergy;

    double bridgeForce = 0.0;
    for (auto& mode : modes)
    {
        const auto contactAcceleration = contactForce * mode.strikeShape / mode.modalMass;
        const auto stretchingAcceleration = -geometricTensionIncrement
            * mode.waveNumberSquared * mode.current / p.linearDensityKgPerMetre;
        const auto modalAcceleration = contactAcceleration + stretchingAcceleration;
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
    if (!std::isfinite(newSampleRate) || newSampleRate < 22050.0
        || newSampleRate > 384000.0)
    {
        prepared = false;
        activeModes = 0;
        return false;
    }

    try
    {
        CoupledOrthotropicPlateSoundboard::Parameters parameters;
        parameters.sampleRate = newSampleRate;
        parameters.modalLossFactor = 0.025;
        parameters.radiationObservationDistanceMetres = 1.50;
        parameters.airDensityKgPerCubicMetre = 1.20;
        parameters.speedOfSoundMetresPerSecond = 343.0;
        parameters.radiationQuadratureX = 12;
        parameters.radiationQuadratureY = 10;
        parameters.plate.elementsX = 8;
        parameters.plate.elementsY = 6;
        parameters.plate.lengthXMetres = 1.70;
        parameters.plate.lengthYMetres = 1.30;
        parameters.plate.arealDensityKgPerSquareMetre = 7.0;
        const OrthotropicPlateMaterial spruce {
            15.8e9, 0.85e9, 0.84e9, 0.3, 0.01
        };
        if (!spruce.calculateBendingRigidity(parameters.plate.bendingRigidity))
            return false;
        parameters.plate.elementMaterialAnglesRadians.assign(
            parameters.plate.elementsX * parameters.plate.elementsY, 0.23);
        parameters.plate.eigen.modeCount = modeCount;
        parameters.plate.eigen.maximumIterations = 128;
        parameters.plate.eigen.maximumMassSolveIterations = 600;
        parameters.plate.eigen.eigenTolerance = 1.0e-9;
        parameters.plate.eigen.massSolveTolerance = 1.0e-11;
        if (!CoupledOrthotropicPlateEigenmodes::makeClampedPerimeterDofs(
                parameters.plate.elementsX, parameters.plate.elementsY,
                parameters.plate.fixedDofIndices))
            return false;
        parameters.bridgePorts.reserve(bridgeZoneCount);
        for (std::size_t zone = 0; zone < bridgeZoneCount; ++zone)
        {
            const auto keyPosition = (static_cast<double>(zone) + 0.5)
                / static_cast<double>(bridgeZoneCount);
            parameters.bridgePorts.push_back({
                0.10 + 0.80 * keyPosition, 0.12
            });
        }
        return prepare(parameters);
    }
    catch (...)
    {
        prepared = false;
        plate.reset();
        activeModes = 0;
        return false;
    }
}

bool Soundboard::prepare(
    const CoupledOrthotropicPlateSoundboard::Parameters& parameters) noexcept
{
    prepared = false;
    activeModes = 0;
    const auto newSampleRate = parameters.sampleRate;
    if (!std::isfinite(newSampleRate) || newSampleRate < 22050.0
        || newSampleRate > 384000.0
        || parameters.plate.eigen.modeCount == 0
        || parameters.plate.eigen.modeCount > modeCount
        || parameters.bridgePorts.size() != bridgeZoneCount)
        return false;

    try
    {
        auto candidate = std::make_unique<CoupledOrthotropicPlateSoundboard>();
        if (!candidate->prepare(parameters)
            || candidate->activeModeCount() == 0
            || candidate->activeModeCount() > modeCount
            || candidate->modalFrequency(candidate->activeModeCount() - 1)
                >= newSampleRate * 0.45)
            return false;

        plate = std::move(candidate);
        sampleRate = newSampleRate;
        activeModes = plate->activeModeCount();
        pendingZoneForces.fill(0.0);
        lastSampleBridgeForceByZoneNewtons.fill(0.0);
        lastSampleDiscretePortVelocity.fill(0.0);
        lastSampleDiscretePortVelocityOffset.fill(0.0);
        nextSampleDiscretePortVelocityOffset.fill(0.0);
        nextSampleMidpointDisplacementOffset.fill(0.0);
        modalDiscreteInputWorkByBridgeZoneJoules.fill(0.0);
        lastSampleInputWorkByBridgeZoneJoules.fill(0.0);
        for (auto& row : discretePortVelocityCompliance)
            row.fill(0.0);
        for (auto& row : midpointDisplacementCompliance)
            row.fill(0.0);
        for (std::size_t row = 0; row < bridgeZoneCount; ++row)
            for (std::size_t column = 0; column < bridgeZoneCount; ++column)
            {
                discretePortVelocityCompliance[row][column] =
                    plate->discretePortVelocityComplianceAtBridgePorts(row, column);
                midpointDisplacementCompliance[row][column] =
                    plate->midpointDisplacementComplianceAtBridgePorts(row, column);
            }
        modalDiscreteInputWorkJoules = 0.0;
        modalDiscreteDissipationJoules = 0.0;
        discreteEnergyLedgerEnabled = false;
        prepared = true;
        updateNextSampleAffineMaps();
        return true;
    }
    catch (...)
    {
        plate.reset();
        activeModes = 0;
        return false;
    }
}

void Soundboard::reset() noexcept
{
    if (plate)
        plate->reset();
    pendingZoneForces.fill(0.0);
    lastSampleBridgeForceByZoneNewtons.fill(0.0);
    lastSampleDiscretePortVelocity.fill(0.0);
    lastSampleDiscretePortVelocityOffset.fill(0.0);
    lastSampleInputWorkByBridgeZoneJoules.fill(0.0);
    modalDiscreteInputWorkByBridgeZoneJoules.fill(0.0);
    modalDiscreteInputWorkJoules = 0.0;
    modalDiscreteDissipationJoules = 0.0;
    if (prepared)
        updateNextSampleAffineMaps();
    else
    {
        nextSampleDiscretePortVelocityOffset.fill(0.0);
        nextSampleMidpointDisplacementOffset.fill(0.0);
    }
}

double Soundboard::zoneCoordinate(double normalizedKeyPosition) noexcept
{
    const auto key = std::clamp(normalizedKeyPosition, 0.0, 1.0);
    return std::clamp(key * static_cast<double>(bridgeZoneCount) - 0.5,
        0.0, static_cast<double>(bridgeZoneCount - 1));
}

void Soundboard::distributeBridgeForce(BridgeZoneForces& zoneForces,
                                       double bridgeForceNewtons,
                                       double normalizedKeyPosition) noexcept
{
    if (!std::isfinite(bridgeForceNewtons)
        || !std::isfinite(normalizedKeyPosition))
        return;
    const auto coordinate = zoneCoordinate(normalizedKeyPosition);
    const auto low = static_cast<std::size_t>(std::floor(coordinate));
    const auto high = std::min(low + 1, bridgeZoneCount - 1);
    const auto fraction = coordinate - static_cast<double>(low);
    zoneForces[low] += bridgeForceNewtons * (1.0 - fraction);
    if (high != low)
        zoneForces[high] += bridgeForceNewtons * fraction;
}

Soundboard::NextSampleBridgePortStates Soundboard::nextSampleBridgePortStates(
    const BridgeZoneForces& zoneForces) const noexcept
{
    NextSampleBridgePortStates result;
    if (!prepared)
        return result;
    // One eight-zone affine response is shared by every active course.
    // Preserve the original ascending source-zone summation order.
    for (std::size_t row = 0; row < bridgeZoneCount; ++row)
    {
        auto displacement = nextSampleMidpointDisplacementOffset[row];
        auto velocity = nextSampleDiscretePortVelocityOffset[row];
        for (std::size_t column = 0; column < bridgeZoneCount; ++column)
        {
            displacement += midpointDisplacementCompliance[row][column]
                * zoneForces[column];
            velocity += discretePortVelocityCompliance[row][column]
                * zoneForces[column];
        }
        result.midpointDisplacementMetres[row] = displacement;
        result.discreteVelocityMetresPerSecond[row] = velocity;
    }
    return result;
}

Soundboard::InterpolatedNextSamplePortState Soundboard::nextSamplePortStateAt(
    double normalizedKeyPosition,
    const NextSampleBridgePortStates& portStates) const noexcept
{
    if (!prepared || !std::isfinite(normalizedKeyPosition))
        return {};
    const auto coordinate = zoneCoordinate(normalizedKeyPosition);
    const auto low = static_cast<std::size_t>(std::floor(coordinate));
    const auto high = std::min(low + 1, bridgeZoneCount - 1);
    const auto fraction = coordinate - static_cast<double>(low);
    return {
        portStates.midpointDisplacementMetres[low] * (1.0 - fraction)
            + portStates.midpointDisplacementMetres[high] * fraction,
        portStates.discreteVelocityMetresPerSecond[low] * (1.0 - fraction)
            + portStates.discreteVelocityMetresPerSecond[high] * fraction
    };
}

double Soundboard::nextSampleMidpointDisplacementAt(
    double normalizedKeyPosition, const BridgeZoneForces& zoneForces) const noexcept
{
    if (!prepared || !std::isfinite(normalizedKeyPosition))
        return 0.0;
    const auto valueAtZone = [&](std::size_t row) noexcept
    {
        double value = nextSampleMidpointDisplacementOffset[row];
        for (std::size_t column = 0; column < bridgeZoneCount; ++column)
            value += midpointDisplacementCompliance[row][column] * zoneForces[column];
        return value;
    };
    const auto coordinate = zoneCoordinate(normalizedKeyPosition);
    const auto low = static_cast<std::size_t>(std::floor(coordinate));
    const auto high = std::min(low + 1, bridgeZoneCount - 1);
    const auto fraction = coordinate - static_cast<double>(low);
    return valueAtZone(low) * (1.0 - fraction) + valueAtZone(high) * fraction;
}

double Soundboard::nextSampleDiscreteVelocityAt(
    double normalizedKeyPosition, const BridgeZoneForces& zoneForces) const noexcept
{
    if (!prepared || !std::isfinite(normalizedKeyPosition))
        return 0.0;
    const auto valueAtZone = [&](std::size_t row) noexcept
    {
        double value = nextSampleDiscretePortVelocityOffset[row];
        for (std::size_t column = 0; column < bridgeZoneCount; ++column)
            value += discretePortVelocityCompliance[row][column] * zoneForces[column];
        return value;
    };
    const auto coordinate = zoneCoordinate(normalizedKeyPosition);
    const auto low = static_cast<std::size_t>(std::floor(coordinate));
    const auto high = std::min(low + 1, bridgeZoneCount - 1);
    const auto fraction = coordinate - static_cast<double>(low);
    return valueAtZone(low) * (1.0 - fraction) + valueAtZone(high) * fraction;
}

void Soundboard::addBridgeForce(double bridgeForceNewtons,
                                double normalizedKeyPosition) noexcept
{
    if (!prepared || !std::isfinite(bridgeForceNewtons)
        || !std::isfinite(normalizedKeyPosition))
        return;
    BridgeZoneForces distributed {};
    distributeBridgeForce(distributed, bridgeForceNewtons, normalizedKeyPosition);
    for (std::size_t zone = 0; zone < bridgeZoneCount; ++zone)
        if (distributed[zone] != 0.0)
        {
            (void) plate->addBridgeForce(zone, distributed[zone]);
            pendingZoneForces[zone] += distributed[zone];
        }
}

double Soundboard::bridgeDisplacementAt(double normalizedKeyPosition) const noexcept
{
    if (!prepared || !std::isfinite(normalizedKeyPosition))
        return 0.0;
    const auto coordinate = zoneCoordinate(normalizedKeyPosition);
    const auto low = static_cast<std::size_t>(std::floor(coordinate));
    const auto high = std::min(low + 1, bridgeZoneCount - 1);
    const auto fraction = coordinate - static_cast<double>(low);
    return plate->displacementAtBridgePort(low) * (1.0 - fraction)
        + plate->displacementAtBridgePort(high) * fraction;
}

double Soundboard::bridgeVelocityAt(double normalizedKeyPosition) const noexcept
{
    if (!prepared || !std::isfinite(normalizedKeyPosition))
        return 0.0;
    const auto coordinate = zoneCoordinate(normalizedKeyPosition);
    const auto low = static_cast<std::size_t>(std::floor(coordinate));
    const auto high = std::min(low + 1, bridgeZoneCount - 1);
    const auto fraction = coordinate - static_cast<double>(low);
    return plate->velocityAtBridgePort(low) * (1.0 - fraction)
        + plate->velocityAtBridgePort(high) * fraction;
}

void Soundboard::updateNextSampleAffineMaps() noexcept
{
    if (!prepared)
        return;
    for (std::size_t zone = 0; zone < bridgeZoneCount; ++zone)
    {
        nextSampleDiscretePortVelocityOffset[zone] =
            plate->discretePortVelocityOffsetForNextSampleAtBridgePort(zone);
        nextSampleMidpointDisplacementOffset[zone] =
            plate->midpointDisplacementOffsetForNextSampleAtBridgePort(zone);
    }
}

double Soundboard::render() noexcept
{
    if (!prepared)
        return 0.0;

    if (discreteEnergyLedgerEnabled)
    {
        const auto inputWork = plate->discreteInputWorkJoulesForNextSample(
            pendingZoneForces.data(), pendingZoneForces.size());
        const auto dissipation = plate->discreteDissipationJoulesForNextSample(
            pendingZoneForces.data(), pendingZoneForces.size());
        modalDiscreteInputWorkJoules += inputWork;
        modalDiscreteDissipationJoules += dissipation;
        for (std::size_t zone = 0; zone < bridgeZoneCount; ++zone)
        {
            const auto force = pendingZoneForces[zone];
            const auto offset =
                plate->discretePortVelocityOffsetForNextSampleAtBridgePort(zone);
            const auto velocity = plate->predictDiscretePortVelocityAtBridgePort(
                zone, pendingZoneForces.data(), pendingZoneForces.size());
            lastSampleBridgeForceByZoneNewtons[zone] = force;
            lastSampleDiscretePortVelocityOffset[zone] = offset;
            lastSampleDiscretePortVelocity[zone] = velocity;
            const auto work = force * velocity / sampleRate;
            lastSampleInputWorkByBridgeZoneJoules[zone] = work;
            modalDiscreteInputWorkByBridgeZoneJoules[zone] += work;
        }
    }
    else
    {
        lastSampleBridgeForceByZoneNewtons = pendingZoneForces;
        lastSampleDiscretePortVelocity.fill(0.0);
        lastSampleDiscretePortVelocityOffset.fill(0.0);
        lastSampleInputWorkByBridgeZoneJoules.fill(0.0);
    }

    (void) plate->render();
    pendingZoneForces.fill(0.0);
    updateNextSampleAffineMaps();
    return plate->lastRadiatedPressurePascals();
}

double Soundboard::modalEnergyDiagnosticJoules() const noexcept
{
    return prepared ? plate->modalDiscreteStorageEnergyJoules() : 0.0;
}

double Soundboard::modalDiscreteStorageDiagnosticJoules() const noexcept
{
    return prepared ? plate->modalDiscreteStorageEnergyJoules() : 0.0;
}

void Soundboard::setDiscreteEnergyLedgerEnabled(bool enabled) noexcept
{
    discreteEnergyLedgerEnabled = enabled;
    if (!enabled)
    {
        modalDiscreteInputWorkJoules = 0.0;
        modalDiscreteDissipationJoules = 0.0;
        modalDiscreteInputWorkByBridgeZoneJoules.fill(0.0);
        lastSampleInputWorkByBridgeZoneJoules.fill(0.0);
        lastSampleBridgeForceByZoneNewtons.fill(0.0);
        lastSampleDiscretePortVelocity.fill(0.0);
        lastSampleDiscretePortVelocityOffset.fill(0.0);
    }
}

void Soundboard::requestDiscretePortAffineMapAtBridgeZone(std::size_t zone) const noexcept
{
    (void) zone;
}

double Soundboard::modalFrequency(std::size_t index) const noexcept
{
    return prepared ? plate->modalFrequency(index) : 0.0;
}

double Soundboard::modeShapeAt(std::size_t index, double normalizedX,
                               double normalizedY) const noexcept
{
    return prepared ? plate->modeShapeAt(index, normalizedX, normalizedY) : 0.0;
}

Soundboard::Mobility Soundboard::mobilityAt(double normalizedX, double normalizedY,
                                             double frequencyHz) const noexcept
{
    if (!prepared)
        return {};
    const auto value = plate->mobilityAt(normalizedX, normalizedY, frequencyHz);
    return { value.conductanceSecondsPerKg, value.susceptanceSecondsPerKg };
}

Soundboard::RadiationTransfer Soundboard::radiationTransferForMode(
    std::size_t index) const noexcept
{
    if (!prepared)
        return {};
    const auto value = plate->radiationTransferForMode(index);
    return { value.real, value.imag };
}

double Soundboard::modalLossFactor(std::size_t index) const noexcept
{
    return prepared ? plate->modalLossFactor(index) : 0.0;
}

double Soundboard::modalMassKg(std::size_t index) const noexcept
{
    return prepared ? plate->modalMassKg(index) : 0.0;
}

double Soundboard::modalT60Seconds(std::size_t index) const noexcept
{
    return prepared ? plate->modalT60Seconds(index) : 0.0;
}

double Soundboard::render(double bridgeForceNewtons) noexcept
{
    addBridgeForce(bridgeForceNewtons, 0.5);
    return render();
}

} // namespace gameand::physics
