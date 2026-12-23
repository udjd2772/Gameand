#include "ModalPiano.h"
#include "SoundboardModalCalibration.h"
#include "SoundboardModalSensitivity.h"
#include "SoundboardModalMeasurementCsv.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdlib>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <memory>

using namespace gameand::physics;

namespace
{
void require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

double correlation(const std::array<double, 24000>& x, std::size_t start,
                   std::size_t count, std::size_t lag)
{
    double xy = 0.0, xx = 0.0, yy = 0.0;
    for (std::size_t i = start; i < start + count; ++i)
    {
        xy += x[i] * x[i + lag];
        xx += x[i] * x[i];
        yy += x[i + lag] * x[i + lag];
    }
    const auto denominator = std::sqrt(xx * yy);
    return denominator > 1.0e-30 ? xy / denominator : 0.0;
}
}

int main()
{
    static_assert(sizeof(Soundboard) < 16U * 1024U,
                  "soundboard modal storage must remain off the stack");
    Soundboard unpreparedBoard;
    unpreparedBoard.reset();
    require(unpreparedBoard.render() == 0.0,
            "reset before prepare must be safe and silent");
    constexpr double sr = 48000.0;
    ModalString string;
    ModalString::Parameters p;
    p.sampleRate = sr;
    p.lengthMetres = 1.18;
    p.fundamentalHz = 110.0;
    p.inharmonicity = 0.00035;
    p.tensionNewtons = 700.0;
    p.linearDensityKgPerMetre = 0.01;
    p.strikePosition = 0.137;
    p.hammerWidthMetres = 0.009;
    p.feltStiffnessNPerM15 = 500000.0;
    p.feltDampingNsPerM15 = 12.0;
    require(string.prepare(p), "modal string must prepare from physical parameters");
    require(std::abs(string.modalFrequency(0) - 110.0) < 1.0e-9,
            "fundamental mode must match the requested pitch");
    require(string.modalFrequency(1) > 220.0,
            "stiff-string inharmonicity must raise upper partials");

    string.strike(2.2);
    require(string.hammerContactActive(), "strike must start a hammer contact event");
    std::array<double, 24000> bridgeForce {};
    double peak = 0.0;
    for (auto& sample : bridgeForce)
    {
        sample = string.renderBridgeForce();
        require(std::isfinite(sample), "bridge force must remain finite");
        peak = std::max(peak, std::abs(sample));
    }
    require(!string.hammerContactActive(), "felt contact must end after rebound");
    require(string.hammerContactSamples() >= 10 && string.hammerContactSamples() < 1000,
            "felt contact must have a finite, physically bounded duration");
    require(string.maximumHammerCompressionMetres() > 0.0001
            && string.maximumHammerCompressionMetres() < 0.01,
            "hammer compression must remain within a plausible millimetre scale");
    require(peak > 1.0e-8, "nonlinear hammer contact must excite measurable bridge force");

    // Mid-plane stretching adds a shared, amplitude-dependent tension:
    // exciting the same string with EA enabled must produce a nonzero
    // geometric tension increment and a different coupled modal response.
    auto stretchingParameters = p;
    stretchingParameters.axialRigidityNewtons = 1.0e7;
    auto linearParameters = p;
    linearParameters.axialRigidityNewtons = 0.0;
    ModalString stretchingString;
    ModalString linearReference;
    require(stretchingString.prepare(stretchingParameters)
            && linearReference.prepare(linearParameters),
        "geometrically nonlinear and linear reference strings must prepare");
    stretchingString.strike(5.0);
    linearReference.strike(5.0);
    double stretchingResponseDifference = 0.0;
    for (int i = 0; i < 4096; ++i)
    {
        const auto nonlinearForce = stretchingString.renderBridgeForce();
        const auto linearForce = linearReference.renderBridgeForce();
        require(std::isfinite(nonlinearForce) && std::isfinite(linearForce)
                && std::isfinite(stretchingString.lastGeometricTensionIncrementNewtons()),
            "geometric string tension and bridge force must remain finite");
        stretchingResponseDifference += std::abs(nonlinearForce - linearForce);
    }
    require(stretchingString.lastGeometricTensionIncrementNewtons() > 0.0
            && stretchingResponseDifference > 1.0e-8,
        "transverse string motion must generate amplitude-dependent tension and cross-modal response");

    // The damper pedal removes the external damper loss while retaining
    // internal string losses. Compare matched strikes with and without pedal.
    auto pedalParameters = p;
    pedalParameters.damperLossPerSecond = 4.0;
    ModalString dampedString;
    ModalString sustainedString;
    require(dampedString.prepare(pedalParameters)
            && sustainedString.prepare(pedalParameters),
        "damper response strings must prepare");
    require(sustainedString.setDamperPedalPosition(1.0)
            && !sustainedString.setDamperPedalPosition(1.1),
        "damper pedal position must accept only the normalized physical range");
    dampedString.strike(2.2);
    sustainedString.strike(2.2);
    double dampedTailEnergy = 0.0;
    double sustainedTailEnergy = 0.0;
    for (int i = 0; i < 24000; ++i)
    {
        const auto dampedForce = dampedString.renderBridgeForce();
        const auto sustainedForce = sustainedString.renderBridgeForce();
        if (i >= 12000)
        {
            dampedTailEnergy += dampedForce * dampedForce;
            sustainedTailEnergy += sustainedForce * sustainedForce;
        }
    }
    require(sustainedTailEnergy > dampedTailEnergy * 1.2,
        "released dampers must retain more string vibration than engaged dampers");

    // Faster hammer motion should compress the nonlinear felt further.
    ModalString harderStrike;
    require(harderStrike.prepare(p), "second hammer test string must prepare");
    harderStrike.strike(3.5);
    for (int i = 0; i < 24000; ++i)
        (void) harderStrike.renderBridgeForce();
    require(harderStrike.maximumHammerCompressionMetres()
                > string.maximumHammerCompressionMetres(),
            "higher hammer velocity must increase felt compression");

    const auto expectedLag = static_cast<std::size_t>(std::llround(sr / p.fundamentalHz));
    double best = -1.0;
    std::size_t bestLag = expectedLag;
    for (std::size_t lag = expectedLag - 3; lag <= expectedLag + 3; ++lag)
    {
        const auto value = correlation(bridgeForce, 3000, 12000, lag);
        if (value > best)
        {
            best = value;
            bestLag = lag;
        }
    }
    require(best > 0.75, "bridge force must retain a periodic string fundamental");
    require(std::abs(sr / static_cast<double>(bestLag) - p.fundamentalHz)
                / p.fundamentalHz < 0.01,
            "measured bridge-force period must match the string fundamental");

    auto portBoard = std::make_unique<Soundboard>();
    require(portBoard->prepare(sr), "bridge port test board must prepare");
    require(portBoard->bridgeDisplacementAt(0.5) == 0.0
            && portBoard->bridgeVelocityAt(0.5) == 0.0,
            "reset bridge port must begin at zero displacement and velocity");
    // A port read registers the spatial location whose state active courses
    // need on the next sample. The impulse response must include every
    // retained board mode, not only a truncated low-frequency subset.
    constexpr double portKeyPosition = 0.5;
    constexpr double portY = 0.12;
    // Independent exact constant-force response of the mass-normalized
    // coupled modes. The public bridge coordinate interpolates the two
    // adjacent port centres for key position 0.5 (zones 3 and 4).
    constexpr double lowerZoneCentre = 3.5 / 8.0;
    constexpr double upperZoneCentre = 4.5 / 8.0;
    constexpr double lowerPortX = 0.10 + 0.80 * lowerZoneCentre;
    constexpr double upperPortX = 0.10 + 0.80 * upperZoneCentre;
    double expectedPortDisplacement = 0.0;
    double expectedPortVelocity = 0.0;
    for (std::size_t mode = 0; mode < portBoard->activeModeCount(); ++mode)
    {
        const auto lowerShape = portBoard->modeShapeAt(mode, lowerPortX, portY);
        const auto upperShape = portBoard->modeShapeAt(mode, upperPortX, portY);
        const auto interpolatedShape = 0.5 * (lowerShape + upperShape);
        const auto omega = 2.0 * 3.1415926535897932384626433832795
            * portBoard->modalFrequency(mode);
        const auto sigma = std::log(1000.0) / portBoard->modalT60Seconds(mode);
        const auto dampedOmega = std::sqrt(std::max(0.0,
            omega * omega - sigma * sigma));
        const auto decay = std::exp(-sigma / sr);
        const auto sineOverDamped = dampedOmega > omega * 1.0e-10
            ? std::sin(dampedOmega / sr) / dampedOmega : 1.0 / sr;
        const auto forceScale = (1.0 - decay
            * (std::cos(dampedOmega / sr) + sigma * sineOverDamped))
            / (omega * omega);
        expectedPortDisplacement += 75.0 * interpolatedShape * interpolatedShape
            * forceScale / portBoard->modalMassKg(mode);
        expectedPortVelocity += 75.0 * interpolatedShape * interpolatedShape
            * decay * sineOverDamped / portBoard->modalMassKg(mode);
    }
    (void) portBoard->bridgeDisplacementAt(portKeyPosition);
    (void) portBoard->bridgeVelocityAt(portKeyPosition);
    portBoard->addBridgeForce(75.0, portKeyPosition);
    (void) portBoard->render();
    const auto actualPortDisplacement = portBoard->bridgeDisplacementAt(portKeyPosition);
    const auto actualPortVelocity = portBoard->bridgeVelocityAt(portKeyPosition);
    require(std::isfinite(actualPortDisplacement)
            && std::isfinite(actualPortVelocity)
            && (std::abs(actualPortDisplacement) > 0.0
                || std::abs(actualPortVelocity) > 0.0),
            "shared soundboard must expose a finite, force-driven bridge port state");
    require(std::abs(actualPortDisplacement - expectedPortDisplacement)
                <= std::max(1.0e-18, std::abs(expectedPortDisplacement) * 1.0e-10),
            "reciprocal bridge displacement must match the compensated full-bank reference");
    require(std::abs(actualPortVelocity - expectedPortVelocity)
                <= std::max(1.0e-15, std::abs(expectedPortVelocity) * 1.0e-10),
            "physical bridge velocity must match the exact endpoint velocity of the full modal basis");
    portBoard->reset();
    require(portBoard->bridgeDisplacementAt(0.5) == 0.0
            && portBoard->bridgeVelocityAt(0.5) == 0.0,
            "soundboard reset must clear reciprocal bridge port state");

    // Sparse force-zone dispatch must be algebraically equivalent to loading
    // each bridge zone independently. This exercises two distinct force-mask
    // bits across the configured coupled orthotropic plate modes and their
    // reciprocal displacement/velocity projections over a nontrivial transient.
    // A bridge port connected after the board is already moving must recover
    // its exact current displacement and physical velocity projections on first access.
    {
        Soundboard delayedPortBoard, continuouslyProjectedBoard;
        require(delayedPortBoard.prepare(sr) && continuouslyProjectedBoard.prepare(sr),
                "delayed-port projection boards must prepare");
        constexpr double drivenZone = 0.08;
        constexpr double lateZone = 0.82;
        for (int sample = 0; sample < 96; ++sample)
        {
            const auto force = 1.3 * std::sin(0.073 * static_cast<double>(sample));
            delayedPortBoard.addBridgeForce(force, drivenZone);
            continuouslyProjectedBoard.addBridgeForce(force, drivenZone);
            (void) delayedPortBoard.bridgeDisplacementAt(drivenZone);
            (void) delayedPortBoard.bridgeVelocityAt(drivenZone);
            (void) continuouslyProjectedBoard.bridgeDisplacementAt(drivenZone);
            (void) continuouslyProjectedBoard.bridgeVelocityAt(drivenZone);
            (void) continuouslyProjectedBoard.bridgeDisplacementAt(lateZone);
            (void) continuouslyProjectedBoard.bridgeVelocityAt(lateZone);
            (void) delayedPortBoard.render();
            (void) continuouslyProjectedBoard.render();
        }
        (void) delayedPortBoard.bridgeDisplacementAt(lateZone);
        (void) delayedPortBoard.bridgeVelocityAt(lateZone);
        (void) continuouslyProjectedBoard.bridgeDisplacementAt(lateZone);
        (void) continuouslyProjectedBoard.bridgeVelocityAt(lateZone);
        (void) delayedPortBoard.render();
        (void) continuouslyProjectedBoard.render();
        const auto delayedDisplacement = delayedPortBoard.bridgeDisplacementAt(lateZone);
        const auto referenceDisplacement = continuouslyProjectedBoard.bridgeDisplacementAt(lateZone);
        const auto delayedVelocity = delayedPortBoard.bridgeVelocityAt(lateZone);
        const auto referenceVelocity = continuouslyProjectedBoard.bridgeVelocityAt(lateZone);
        const auto displacementScale = std::max({1.0e-18, std::abs(delayedDisplacement),
                                                   std::abs(referenceDisplacement)});
        const auto velocityScale = std::max({1.0e-18, std::abs(delayedVelocity),
                                               std::abs(referenceVelocity)});
        require(std::abs(delayedDisplacement - referenceDisplacement)
                    <= 2.0e-11 * displacementScale
                && std::abs(delayedVelocity - referenceVelocity)
                    <= 2.0e-11 * velocityScale,
                "first request of a previously unprojected bridge port must recover current displacement and physical velocity projections");
    }

    Soundboard combinedZoneBoard, firstZoneBoard, secondZoneBoard;
    require(combinedZoneBoard.prepare(sr) && firstZoneBoard.prepare(sr)
            && secondZoneBoard.prepare(sr),
            "multi-zone superposition boards must prepare");
    constexpr double firstZonePosition = 0.08;  // zone 0
    constexpr double secondZonePosition = 0.82; // zone 6
    for (int sample = 0; sample < 256; ++sample)
    {
        const auto firstForce = sample < 48
            ? 3.0 * std::sin(0.17 * static_cast<double>(sample)) : 0.0;
        const auto secondForce = sample >= 24 && sample < 96
            ? -1.7 * std::cos(0.11 * static_cast<double>(sample)) : 0.0;
        combinedZoneBoard.addBridgeForce(firstForce, firstZonePosition);
        combinedZoneBoard.addBridgeForce(secondForce, secondZonePosition);
        firstZoneBoard.addBridgeForce(firstForce, firstZonePosition);
        secondZoneBoard.addBridgeForce(secondForce, secondZonePosition);
        (void) combinedZoneBoard.bridgeDisplacementAt(firstZonePosition);
        (void) combinedZoneBoard.bridgeVelocityAt(firstZonePosition);
        (void) combinedZoneBoard.bridgeDisplacementAt(secondZonePosition);
        (void) combinedZoneBoard.bridgeVelocityAt(secondZonePosition);
        (void) firstZoneBoard.bridgeDisplacementAt(firstZonePosition);
        (void) firstZoneBoard.bridgeVelocityAt(firstZonePosition);
        (void) secondZoneBoard.bridgeDisplacementAt(secondZonePosition);
        (void) secondZoneBoard.bridgeVelocityAt(secondZonePosition);
        const auto combinedPressure = combinedZoneBoard.render();
        const auto firstPressure = firstZoneBoard.render();
        const auto secondPressure = secondZoneBoard.render();
        const auto combinedFirstDisplacement = combinedZoneBoard.bridgeDisplacementAt(firstZonePosition);
        const auto firstOnlyDisplacement = firstZoneBoard.bridgeDisplacementAt(firstZonePosition);
        const auto secondOnlyAtFirst = secondZoneBoard.bridgeDisplacementAt(firstZonePosition);
        const auto combinedSecondDisplacement = combinedZoneBoard.bridgeDisplacementAt(secondZonePosition);
        const auto firstOnlyAtSecond = firstZoneBoard.bridgeDisplacementAt(secondZonePosition);
        const auto secondOnlyDisplacement = secondZoneBoard.bridgeDisplacementAt(secondZonePosition);
        const auto combinedFirstVelocity = combinedZoneBoard.bridgeVelocityAt(firstZonePosition);
        const auto firstOnlyVelocity = firstZoneBoard.bridgeVelocityAt(firstZonePosition);
        const auto secondOnlyVelocityAtFirst = secondZoneBoard.bridgeVelocityAt(firstZonePosition);
        const auto combinedSecondVelocity = combinedZoneBoard.bridgeVelocityAt(secondZonePosition);
        const auto firstOnlyVelocityAtSecond = firstZoneBoard.bridgeVelocityAt(secondZonePosition);
        const auto secondOnlyVelocity = secondZoneBoard.bridgeVelocityAt(secondZonePosition);
        const auto firstDisplacementError = combinedFirstDisplacement
            - (firstOnlyDisplacement + secondOnlyAtFirst);
        const auto secondDisplacementError = combinedSecondDisplacement
            - (firstOnlyAtSecond + secondOnlyDisplacement);
        const auto firstVelocityError = combinedFirstVelocity
            - (firstOnlyVelocity + secondOnlyVelocityAtFirst);
        const auto secondVelocityError = combinedSecondVelocity
            - (firstOnlyVelocityAtSecond + secondOnlyVelocity);
        const auto pressureError = combinedPressure - (firstPressure + secondPressure);
        const auto pressureScale = std::max({1.0e-18, std::abs(combinedPressure),
            std::abs(firstPressure) + std::abs(secondPressure)});
        const auto firstDisplacementScale = std::max({1.0e-18,
            std::abs(combinedFirstDisplacement),
            std::abs(firstOnlyDisplacement) + std::abs(secondOnlyAtFirst)});
        const auto secondDisplacementScale = std::max({1.0e-18,
            std::abs(combinedSecondDisplacement),
            std::abs(firstOnlyAtSecond) + std::abs(secondOnlyDisplacement)});
        const auto firstVelocityScale = std::max({1.0e-18,
            std::abs(combinedFirstVelocity),
            std::abs(firstOnlyVelocity) + std::abs(secondOnlyVelocityAtFirst)});
        const auto secondVelocityScale = std::max({1.0e-18,
            std::abs(combinedSecondVelocity),
            std::abs(firstOnlyVelocityAtSecond) + std::abs(secondOnlyVelocity)});
        require(std::abs(pressureError) <= 2.0e-11 * pressureScale
                && std::abs(firstDisplacementError) <= 2.0e-11 * firstDisplacementScale
                && std::abs(secondDisplacementError) <= 2.0e-11 * secondDisplacementScale
                && std::abs(firstVelocityError) <= 2.0e-11 * firstVelocityScale
                && std::abs(secondVelocityError) <= 2.0e-11 * secondVelocityScale,
                "sparse multi-zone soundboard response must equal independent-zone superposition");
    }

    // The board's next-sample midpoint displacement and discrete-gradient
    // velocity are affine functions of the eight bridge-zone forces. Verify
    // the complete interpolated key-position map, including the force routing
    // weights used by addBridgeForce(), against an independently advanced board.
    {
        Soundboard mapSource, drivenBoard;
        require(mapSource.prepare(sr) && drivenBoard.prepare(sr),
                "affine port-map boards must prepare");
        mapSource.setDiscreteEnergyLedgerEnabled(true);
        drivenBoard.setDiscreteEnergyLedgerEnabled(true);
        constexpr double mapPosition = 0.56;
        constexpr double secondPosition = 0.31;
        constexpr std::size_t mapZone = 4;
        constexpr double precedingForce = 13.0;
        constexpr double currentForce = -27.0;
        constexpr double secondCurrentForce = 9.5;
        const auto zoneWeights = [](double position)
        {
            std::array<double, Soundboard::bridgeZoneCount> weights {};
            const auto coordinate = std::clamp(
                position * static_cast<double>(Soundboard::bridgeZoneCount) - 0.5,
                0.0, static_cast<double>(Soundboard::bridgeZoneCount - 1));
            const auto low = static_cast<std::size_t>(std::floor(coordinate));
            const auto high = std::min(low + 1, Soundboard::bridgeZoneCount - 1);
            const auto fraction = coordinate - static_cast<double>(low);
            weights[low] += 1.0 - fraction;
            weights[high] += fraction;
            return weights;
        };
        const auto observationWeights = zoneWeights(mapPosition);
        const auto firstForceWeights = zoneWeights(mapPosition);
        const auto secondForceWeights = zoneWeights(secondPosition);
        std::array<double, Soundboard::bridgeZoneCount> appliedForces {};
        for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
            appliedForces[zone] = currentForce * firstForceWeights[zone]
                + secondCurrentForce * secondForceWeights[zone];

        const std::array<Soundboard*, 2> mapBoards { &mapSource, &drivenBoard };
        for (auto* candidate : mapBoards)
        {
            (void) candidate->bridgeDisplacementAt(mapPosition);
            (void) candidate->bridgeVelocityAt(mapPosition);
            candidate->addBridgeForce(precedingForce, mapPosition);
            (void) candidate->render();
        }

        double predictedMidpointDisplacement = 0.0;
        for (std::size_t rowZone = 0;
             rowZone < Soundboard::bridgeZoneCount; ++rowZone)
        {
            if (observationWeights[rowZone] == 0.0)
                continue;
            auto portMidpoint =
                mapSource.modalMidpointDisplacementOffsetForNextSampleAtBridgeZone(
                    rowZone);
            for (std::size_t columnZone = 0;
                 columnZone < Soundboard::bridgeZoneCount; ++columnZone)
                portMidpoint +=
                    mapSource.modalMidpointDisplacementComplianceAtBridgeZones(
                        rowZone, columnZone) * appliedForces[columnZone];
            predictedMidpointDisplacement +=
                observationWeights[rowZone] * portMidpoint;
        }

        auto predictedDiscreteVelocity =
            mapSource.modalDiscretePortVelocityOffsetForNextSampleAtBridgeZoneMetresPerSecond(
                mapZone);
        for (std::size_t columnZone = 0;
             columnZone < Soundboard::bridgeZoneCount; ++columnZone)
            predictedDiscreteVelocity +=
                mapSource.modalDiscretePortVelocityComplianceAtBridgeZones(
                    mapZone, columnZone) * appliedForces[columnZone];

        const auto displacementBefore = drivenBoard.bridgeDisplacementAt(mapPosition);
        (void) drivenBoard.bridgeVelocityAt(mapPosition);
        drivenBoard.addBridgeForce(currentForce, mapPosition);
        drivenBoard.addBridgeForce(secondCurrentForce, secondPosition);
        (void) drivenBoard.render();
        const auto displacementAfter = drivenBoard.bridgeDisplacementAt(mapPosition);
        const auto actualMidpointDisplacement =
            0.5 * (displacementBefore + displacementAfter);
        const auto actualDiscreteVelocity =
            drivenBoard.modalDiscretePortVelocityAtBridgeZoneMetresPerSecond(mapZone);
        require(std::isfinite(predictedMidpointDisplacement)
                && std::isfinite(predictedDiscreteVelocity)
                && std::abs(actualMidpointDisplacement - predictedMidpointDisplacement)
                    <= std::max(1.0e-18, std::abs(actualMidpointDisplacement) * 2.0e-10)
                && std::abs(actualDiscreteVelocity - predictedDiscreteVelocity)
                    <= std::max(1.0e-12, std::abs(actualDiscreteVelocity) * 2.0e-10),
                "next-sample affine port maps must reproduce interpolated force routing and the full modal recurrence");
    }
    // The production wrapper also accepts a complete per-instrument plate
    // model. Exercise material-axis fields and rib contributions through the
    // actual Soundboard API, not only through the lower-level assembler.
    CoupledOrthotropicPlateSoundboard::Parameters instrumentModel;
    instrumentModel.sampleRate = sr;
    instrumentModel.modalLossFactor = 0.025;
    instrumentModel.radiationObservationDistanceMetres = 1.50;
    instrumentModel.airDensityKgPerCubicMetre = 1.20;
    instrumentModel.speedOfSoundMetresPerSecond = 343.0;
    instrumentModel.radiationQuadratureX = 8;
    instrumentModel.radiationQuadratureY = 8;
    instrumentModel.plate.elementsX = 4;
    instrumentModel.plate.elementsY = 4;
    instrumentModel.plate.lengthXMetres = 1.70;
    instrumentModel.plate.lengthYMetres = 1.30;
    instrumentModel.plate.arealDensityKgPerSquareMetre = 7.0;
    const OrthotropicPlateMaterial configuredSpruce {
        15.8e9, 0.85e9, 0.84e9, 0.3, 0.01
    };
    require(configuredSpruce.calculateBendingRigidity(
                instrumentModel.plate.bendingRigidity),
        "custom soundboard material must yield a valid complete bending tensor");
    instrumentModel.plate.eigen.modeCount = 6;
    instrumentModel.plate.eigen.maximumIterations = 128;
    instrumentModel.plate.eigen.maximumMassSolveIterations = 600;
    instrumentModel.plate.eigen.eigenTolerance = 1.0e-9;
    instrumentModel.plate.eigen.massSolveTolerance = 1.0e-11;
    require(CoupledOrthotropicPlateEigenmodes::makeClampedPerimeterDofs(
                instrumentModel.plate.elementsX,
                instrumentModel.plate.elementsY,
                instrumentModel.plate.fixedDofIndices),
        "custom soundboard perimeter constraints must be generated");
    for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
    {
        const auto keyPosition = (static_cast<double>(zone) + 0.5)
            / static_cast<double>(Soundboard::bridgeZoneCount);
        instrumentModel.bridgePorts.push_back({ 0.10 + 0.80 * keyPosition, 0.12 });
    }

    auto alignedModel = instrumentModel;
    Soundboard alignedModelBoard;
    require(alignedModelBoard.prepare(alignedModel)
            && alignedModelBoard.activeModeCount() == 6,
        "Soundboard must prepare a caller-supplied six-mode physical plate model");

    auto orientedModel = alignedModel;
    orientedModel.plate.elementMaterialAnglesRadians.resize(16);
    for (std::size_t element = 0; element < 16; ++element)
        orientedModel.plate.elementMaterialAnglesRadians[element] =
            0.15 + 0.07 * static_cast<double>(element % 4)
                + 0.03 * static_cast<double>(element / 4);
    Soundboard orientedModelBoard;
    require(orientedModelBoard.prepare(orientedModel),
        "Soundboard must forward a nonuniform per-element material-axis field");
    bool orientationChangedSpectrum = false;
    for (std::size_t mode = 0; mode < 6; ++mode)
        orientationChangedSpectrum = orientationChangedSpectrum
            || std::abs(orientedModelBoard.modalFrequency(mode)
                         - alignedModelBoard.modalFrequency(mode))
                > 1.0e-9 * std::max(1.0, alignedModelBoard.modalFrequency(mode));
    require(orientationChangedSpectrum,
        "per-element orthotropic material-axis angles must affect the solved spectrum");

    auto ribbedModel = orientedModel;
    ribbedModel.plate.ribs.push_back({
        OrthotropicPlateRibAssembly::Axis::x, 2,
        11.0e9, 2.4e-10, 1.2e-4, 430.0
    });
    Soundboard ribbedModelBoard;
    require(ribbedModelBoard.prepare(ribbedModel),
        "Soundboard must forward conforming rib geometry and material properties");
    bool ribChangedSpectrum = false;
    for (std::size_t mode = 0; mode < 6; ++mode)
        ribChangedSpectrum = ribChangedSpectrum
            || std::abs(ribbedModelBoard.modalFrequency(mode)
                         - orientedModelBoard.modalFrequency(mode))
                > 1.0e-9 * std::max(1.0, orientedModelBoard.modalFrequency(mode));
    require(ribChangedSpectrum,
        "adding a structural rib must change the assembled coupled plate spectrum");

    auto invalidPortModel = orientedModel;
    invalidPortModel.bridgePorts.pop_back();
    Soundboard invalidPortBoard;
    require(!invalidPortBoard.prepare(invalidPortModel),
        "Soundboard must reject a model whose bridge-port count mismatches its fixed interface");
    auto excessiveModeModel = orientedModel;
    excessiveModeModel.plate.eigen.modeCount = Soundboard::modeCount + 1;
    Soundboard excessiveModeBoard;
    require(!excessiveModeBoard.prepare(excessiveModeModel),
        "Soundboard must reject a requested modal count beyond its fixed real-time storage budget");

    Soundboard board;
    require(board.prepare(sr), "production soundboard must prepare from the coupled 2-D orthotropic plate");
    require(board.activeModeCount() == Soundboard::modeCount,
        "production soundboard must retain the configured coupled plate mode set");
    require(board.modalFrequency(0) > 0.0
            && board.modalFrequency(1) > board.modalFrequency(0),
        "coupled plate eigenfrequencies must be positive and sorted");
    for (std::size_t mode = 1; mode < board.activeModeCount(); ++mode)
        require(board.modalFrequency(mode) >= board.modalFrequency(mode - 1),
            "full coupled plate modal bank must remain sorted");

    // Match measured modal shapes to the coupled 2-D board modes. Sensor
    // vectors may have arbitrary sign and amplitude, and the measurement list
    // may not be in ascending frequency order.
    const std::vector<SoundboardModalCalibration::ObservationPoint> sensors = [] {
        std::vector<SoundboardModalCalibration::ObservationPoint> points;
        points.reserve(25);
        for (std::size_t y = 0; y < 5; ++y)
            for (std::size_t x = 0; x < 5; ++x)
                points.push_back({
                    0.10 + 0.20 * static_cast<double>(x),
                    0.10 + 0.20 * static_cast<double>(y),
                    0.75 + 0.05 * static_cast<double>((x + 2 * y) % 5)
                });
        return points;
    }();

    // Logarithmic central-difference sensitivity of the actual coupled plate.
    // For an uncluttered uniform plate, f ~ sqrt(D / rho), so the exact
    // dimensionless derivatives are +1/2 for bending rigidity and -1/2
    // for plate areal density. MAC keeps the same physical mode paired.
    SoundboardModalSensitivity::Report bendingSensitivity;
    require(SoundboardModalSensitivity::evaluate(instrumentModel, sensors,
                SoundboardModalSensitivity::Parameter::PlateBendingRigidityScale,
                1.0e-3, bendingSensitivity),
        "plate bending-rigidity modal sensitivity must be computable");
    require(bendingSensitivity.modes.size() == instrumentModel.plate.eigen.modeCount
            && bendingSensitivity.minimumModalAssuranceCriterion > 1.0 - 1.0e-12,
        "bending sensitivity must retain one-to-one unit-MAC mode correspondence");
    for (const auto& mode : bendingSensitivity.modes)
        require(std::abs(mode.logFrequencySensitivity - 0.5) < 5.0e-6,
            "uniform bending-rigidity logarithmic frequency sensitivity must equal +1/2");

    SoundboardModalSensitivity::Report densitySensitivity;
    require(SoundboardModalSensitivity::evaluate(instrumentModel, sensors,
                SoundboardModalSensitivity::Parameter::PlateArealDensityScale,
                1.0e-3, densitySensitivity),
        "plate areal-density modal sensitivity must be computable");
    require(densitySensitivity.modes.size() == instrumentModel.plate.eigen.modeCount
            && densitySensitivity.minimumModalAssuranceCriterion > 1.0 - 1.0e-12,
        "density sensitivity must retain one-to-one unit-MAC mode correspondence");
    for (const auto& mode : densitySensitivity.modes)
        require(std::abs(mode.logFrequencySensitivity + 0.5) < 5.0e-6,
            "uniform plate-density logarithmic frequency sensitivity must equal -1/2");
    require(!SoundboardModalSensitivity::evaluate(instrumentModel, sensors,
                SoundboardModalSensitivity::Parameter::PlateArealDensityScale,
                0.5, densitySensitivity),
        "invalid relative sensitivity perturbations must be rejected");

    const std::array<std::size_t, 5> shuffledModes { 17, 4, 28, 0, 9 };
    std::vector<SoundboardModalCalibration::MeasuredMode> measuredModes;
    for (std::size_t measuredIndex = 0;
         measuredIndex < shuffledModes.size(); ++measuredIndex)
    {
        const auto sourceMode = shuffledModes[measuredIndex];
        SoundboardModalCalibration::MeasuredMode measured;
        measured.frequencyHz = board.modalFrequency(sourceMode) * 1.002;
        const auto arbitraryScale = measuredIndex % 2 == 0 ? -3.25 : 0.125;
        measured.normalDisplacementMetres.reserve(sensors.size());
        for (const auto& sensor : sensors)
            measured.normalDisplacementMetres.push_back(
                arbitraryScale * board.modeShapeAt(sourceMode,
                    sensor.normalizedX, sensor.normalizedY));
        measuredModes.push_back(std::move(measured));
    }
    SoundboardModalCalibration::Report modalMatch;
    require(SoundboardModalCalibration::compare(
                board, sensors, measuredModes, modalMatch),
        "measured modal data must be comparable with the prepared coupled board");
    require(modalMatch.matches.size() == shuffledModes.size(),
        "each measured mode must receive exactly one model-mode assignment");
    for (std::size_t i = 0; i < shuffledModes.size(); ++i)
    {
        require(modalMatch.matches[i].modelModeIndex == shuffledModes[i],
            "MAC assignment must recover shuffled model modes despite arbitrary measured sign and scale");
        require(modalMatch.matches[i].modalAssuranceCriterion > 1.0 - 1.0e-12,
            "identical sampled mode shapes must produce unit MAC");
        require(std::abs(modalMatch.matches[i].relativeFrequencyError
                         + (0.002 / 1.002)) < 1.0e-12,
            "frequency residual must be reported independently from shape-based matching");
    }
    require(modalMatch.meanModalAssuranceCriterion > 1.0 - 1.0e-12
            && std::abs(modalMatch.rmsRelativeFrequencyError - 0.002 / 1.002)
                < 1.0e-12,
        "modal comparison summary must report mean MAC and RMS relative frequency error");

    // Import measured modal data from the documented versioned CSV format.
    // Sensor shape rows are deliberately written in reverse sensor order to
    // verify that IDs, not file row order, establish the observation mapping.
    std::ostringstream measurementCsv;
    measurementCsv << "GAMEAND_MODAL_MEASUREMENTS,1\n";
    measurementCsv << "# normalized coordinates; metres, hertz and dimensionless weights\n";
    for (std::size_t sensor = 0; sensor < sensors.size(); ++sensor)
        measurementCsv << "SENSOR," << (1000 + sensor) << ','
            << std::setprecision(17) << sensors[sensor].normalizedX << ','
            << sensors[sensor].normalizedY << ',' << sensors[sensor].weight << '\n';
    for (std::size_t modeIndex = 0; modeIndex < shuffledModes.size(); ++modeIndex)
        measurementCsv << "MODE," << (5000 + modeIndex) << ','
            << std::setprecision(17) << measuredModes[modeIndex].frequencyHz << '\n';
    for (std::size_t modeIndex = 0; modeIndex < shuffledModes.size(); ++modeIndex)
        for (std::size_t reverse = sensors.size(); reverse > 0; --reverse)
        {
            const auto sensor = reverse - 1;
            measurementCsv << "SHAPE," << (5000 + modeIndex) << ','
                << (1000 + sensor) << ','
                << std::setprecision(17)
                << measuredModes[modeIndex].normalDisplacementMetres[sensor] << '\n';
        }
    SoundboardModalMeasurementCsv::Dataset importedMeasurements;
    std::string importError;
    std::istringstream validMeasurementStream(measurementCsv.str());
    require(SoundboardModalMeasurementCsv::read(
                validMeasurementStream, importedMeasurements, importError),
        "versioned modal measurement CSV must import successfully");
    require(importedMeasurements.observations.size() == sensors.size()
            && importedMeasurements.measuredModes.size() == measuredModes.size(),
        "CSV import must preserve the complete sensor and measured-mode counts");
    for (std::size_t sensor = 0; sensor < sensors.size(); ++sensor)
        require(importedMeasurements.observations[sensor].normalizedX
                    == sensors[sensor].normalizedX
                && importedMeasurements.observations[sensor].normalizedY
                    == sensors[sensor].normalizedY
                && importedMeasurements.observations[sensor].weight
                    == sensors[sensor].weight,
            "CSV sensor IDs must preserve sensor-row identity and coordinate order");
    SoundboardModalCalibration::Report importedMatch;
    require(SoundboardModalCalibration::compare(board,
                importedMeasurements.observations,
                importedMeasurements.measuredModes, importedMatch),
        "CSV-imported measurements must pass directly into the MAC comparator");
    require(importedMatch.matches.size() == shuffledModes.size(),
        "CSV-imported measured modes must all receive a model-mode assignment");
    for (std::size_t i = 0; i < shuffledModes.size(); ++i)
        require(importedMatch.matches[i].modelModeIndex == shuffledModes[i]
                && importedMatch.matches[i].modalAssuranceCriterion > 1.0 - 1.0e-12,
            "CSV row-order-independent import must preserve modal shape assignments");

    const auto rejectedCsv = [](const std::string& input)
    {
        SoundboardModalMeasurementCsv::Dataset dataset;
        std::string error;
        std::istringstream stream(input);
        return !SoundboardModalMeasurementCsv::read(stream, dataset, error)
            && dataset.observations.empty() && dataset.measuredModes.empty()
            && !error.empty();
    };
    const std::string validTwoSensorPrefix =
        "GAMEAND_MODAL_MEASUREMENTS,1\n"
        "SENSOR,1,0.1,0.1,1\n"
        "SENSOR,2,0.9,0.9,1\n"
        "MODE,1,110\n";
    require(rejectedCsv(
                "GAMEAND_MODAL_MEASUREMENTS,2\n"
                "SENSOR,1,0.1,0.1,1\n"),
        "unsupported measurement CSV versions must be rejected");
    require(rejectedCsv(
                "GAMEAND_MODAL_MEASUREMENTS,1\n"
                "SENSOR,1,0.1,0.1,1\n"
                "SENSOR,2,0.1,0.1,1\n"
                "MODE,1,110\n"
                "SHAPE,1,1,0.2\n"
                "SHAPE,1,2,0.3\n"),
        "duplicate physical sensor coordinates must be rejected during import");
    require(rejectedCsv(validTwoSensorPrefix
                + "SHAPE,1,1,0.2\n"
                + "SHAPE,1,1,0.3\n"
                + "SHAPE,1,2,0.4\n"),
        "duplicate mode/sensor shape records must be rejected");
    require(rejectedCsv(validTwoSensorPrefix
                + "SHAPE,1,1,0.2\n"),
        "incomplete sensor coverage in a measured mode must be rejected");
    require(rejectedCsv(validTwoSensorPrefix
                + "SHAPE,1,1,0\n"
                + "SHAPE,1,2,0\n"),
        "zero-energy imported measured modes must be rejected");

    auto invalidMeasurements = measuredModes;
    invalidMeasurements.front().normalDisplacementMetres.assign(sensors.size(), 0.0);
    SoundboardModalCalibration::Report invalidModalMatch;
    require(!SoundboardModalCalibration::compare(
                board, sensors, invalidMeasurements, invalidModalMatch)
            && invalidModalMatch.matches.empty(),
        "zero-energy measured mode shapes must be rejected and clear the report");
    auto invalidSensors = sensors;
    invalidSensors[0].weight = 0.0;
    require(!SoundboardModalCalibration::compare(
                board, invalidSensors, measuredModes, invalidModalMatch),
        "nonpositive sensor weights must be rejected");
    const std::vector<SoundboardModalCalibration::ObservationPoint> oneSensor {
        sensors.front()
    };
    require(!SoundboardModalCalibration::compare(
                board, oneSensor, measuredModes, invalidModalMatch),
        "a single observation sensor must be rejected because every nonzero mode would have MAC one");
    auto duplicateSensors = sensors;
    duplicateSensors[1] = duplicateSensors[0];
    require(!SoundboardModalCalibration::compare(
                board, duplicateSensors, measuredModes, invalidModalMatch),
        "repeated physical sensor coordinates must be rejected");
    auto tooManyMeasurements = measuredModes;
    while (tooManyMeasurements.size() <= board.activeModeCount())
        tooManyMeasurements.push_back(measuredModes.front());
    require(!SoundboardModalCalibration::compare(
                board, sensors, tooManyMeasurements, invalidModalMatch),
        "more measured modes than model modes must be rejected");

    const auto centreShape = board.modeShapeAt(0, 0.5, 0.5);
    require(std::abs(board.modeShapeAt(0, 0.0, 0.5)) < 1.0e-10
            && std::abs(board.modeShapeAt(0, 1.0, 0.5)) < 1.0e-10
            && std::abs(board.modeShapeAt(0, 0.5, 0.0)) < 1.0e-10
            && std::abs(board.modeShapeAt(0, 0.5, 1.0)) < 1.0e-10,
        "clamped coupled plate eigenmodes must satisfy all perimeter displacement constraints");
    require(std::isfinite(centreShape) && std::abs(centreShape) > 1.0e-8,
        "coupled plate first mode must have a nonzero interior displacement");
    require(board.modalMassKg(0) == 1.0
            && board.modalLossFactor(0) > 0.0
            && board.modalT60Seconds(0) > 0.0,
        "mass-normalized coupled plate modes must expose physical damping and decay diagnostics");

    const auto mobility = board.mobilityAt(0.5, 0.12, board.modalFrequency(0));
    require(mobility.conductanceSecondsPerKg > 0.0
            && std::isfinite(mobility.susceptanceSecondsPerKg),
        "coupled plate point mobility must be passive and finite");
    const auto radiationTransfer = board.radiationTransferForMode(0);
    require(std::isfinite(radiationTransfer.real)
            && std::isfinite(radiationTransfer.imag)
            && std::hypot(radiationTransfer.real, radiationTransfer.imag) > 0.0,
        "coupled plate mode must have a finite nonzero baffled far-field radiation transfer");

    require(board.modalEnergyDiagnosticJoules() == 0.0
            && board.modalDiscreteStorageDiagnosticJoules() == 0.0
            && board.modalDiscreteInputWorkDiagnosticJoules() == 0.0
            && board.modalDiscreteDissipationDiagnosticJoules() == 0.0,
        "prepared coupled plate must begin with zero energy and work ledgers");
    board.setDiscreteEnergyLedgerEnabled(true);
    (void) board.render(75.0);
    const auto excitedStorage = board.modalDiscreteStorageDiagnosticJoules();
    const auto inputWork = board.modalDiscreteInputWorkDiagnosticJoules();
    const auto dissipation = board.modalDiscreteDissipationDiagnosticJoules();
    require(excitedStorage > 0.0 && inputWork > 0.0
            && std::isfinite(dissipation) && dissipation >= 0.0,
        "bridge excitation must populate the coupled plate energy/work state");
    const auto balance = excitedStorage - inputWork + dissipation;
    const auto balanceScale = std::max({excitedStorage, inputWork, dissipation, 1.0e-30});
    require(std::abs(balance) <= 1.0e-9 * balanceScale,
        "coupled plate discrete energy balance must close after a bridge impulse");

    double previousStorage = excitedStorage;
    for (int sample = 0; sample < 128; ++sample)
    {
        (void) board.render();
        const auto storage = board.modalDiscreteStorageDiagnosticJoules();
        require(std::isfinite(storage) && storage >= 0.0
                && storage < previousStorage,
            "unforced damped coupled plate storage must decrease monotonically");
        previousStorage = storage;
    }
    board.setDiscreteEnergyLedgerEnabled(false);
    require(board.modalDiscreteInputWorkDiagnosticJoules() == 0.0
            && board.modalDiscreteDissipationDiagnosticJoules() == 0.0,
        "disabling the optional energy ledger must clear its counters");

    Soundboard multiPortBoard;
    require(multiPortBoard.prepare(sr),
        "multi-port coupled plate must prepare");

    // Batched 8-port response must match the existing scalar port equations.
    constexpr std::array<double, 13> probePositions {{
        0.0, 0.025, 0.10, 0.19, 0.31, 0.42, 0.50,
        0.61, 0.73, 0.82, 0.91, 0.975, 1.0
    }};
    for (int trial = 0; trial < 7; ++trial)
    {
        Soundboard::BridgeZoneForces probeForces {};
        for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
        {
            const auto magnitude = 0.375
                * static_cast<double>((trial + 2) * (static_cast<int>(zone) + 3));
            probeForces[zone] = ((trial + static_cast<int>(zone)) % 2 == 0)
                ? magnitude : -magnitude;
        }
        const auto batched = multiPortBoard.nextSampleBridgePortStates(probeForces);
        for (const auto position : probePositions)
        {
            const auto actual = multiPortBoard.nextSamplePortStateAt(position, batched);
            const auto referenceDisplacement =
                multiPortBoard.nextSampleMidpointDisplacementAt(position, probeForces);
            const auto referenceVelocity =
                multiPortBoard.nextSampleDiscreteVelocityAt(position, probeForces);
            require(std::abs(actual.midpointDisplacementMetres - referenceDisplacement)
                    <= 2.0e-15 * std::max(1.0e-18, std::abs(referenceDisplacement)),
                "batched midpoint port map must match scalar reference");
            require(std::abs(actual.discreteVelocityMetresPerSecond - referenceVelocity)
                    <= 2.0e-15 * std::max(1.0e-18, std::abs(referenceVelocity)),
                "batched discrete-velocity map must match scalar reference");
        }
    }
    multiPortBoard.setDiscreteEnergyLedgerEnabled(true);
    std::array<double, Soundboard::bridgeZoneCount> forceVector {};
    for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
    {
        forceVector[zone] = (zone % 2 == 0 ? 1.0 : -1.0)
            * (2.0 + static_cast<double>(zone));
        const auto position = (static_cast<double>(zone) + 0.5)
            / static_cast<double>(Soundboard::bridgeZoneCount);
        multiPortBoard.addBridgeForce(forceVector[zone], position);
    }
    std::array<double, Soundboard::bridgeZoneCount> predictedVelocity {};
    for (std::size_t row = 0; row < Soundboard::bridgeZoneCount; ++row)
    {
        predictedVelocity[row] =
            multiPortBoard.modalDiscretePortVelocityOffsetForNextSampleAtBridgeZoneMetresPerSecond(row);
        for (std::size_t column = 0; column < Soundboard::bridgeZoneCount; ++column)
        {
            const auto c = multiPortBoard.modalDiscretePortVelocityComplianceAtBridgeZones(
                row, column);
            const auto reciprocal = multiPortBoard.modalDiscretePortVelocityComplianceAtBridgeZones(
                column, row);
            require(std::abs(c - reciprocal) <= 1.0e-12
                    * std::max(1.0, std::abs(c)),
                "coupled plate bridge velocity compliance must be reciprocal");
            predictedVelocity[row] += c * forceVector[column];
        }
    }
    (void) multiPortBoard.render();
    double sumZoneWork = 0.0;
    for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
    {
        const auto actual = multiPortBoard
            .modalDiscretePortVelocityAtBridgeZoneMetresPerSecond(zone);
        require(std::abs(actual - predictedVelocity[zone])
                    <= std::max(1.0e-12, std::abs(predictedVelocity[zone]) * 1.0e-9),
            "simultaneous affine port predictor must reproduce rendered bridge velocity");
        const auto work = multiPortBoard
            .modalDiscreteInputWorkLastSampleAtBridgeZoneJoules(zone);
        const auto reconstructed = multiPortBoard
            .modalBridgeForceLastSampleAtBridgeZoneNewtons(zone) * actual / sr;
        require(std::abs(work - reconstructed)
                    <= 1.0e-10 * std::max({std::abs(work), std::abs(reconstructed), 1.0e-30}),
            "per-zone discrete force and velocity must reconstruct exact input work");
        sumZoneWork += work;
    }
    require(std::abs(sumZoneWork - multiPortBoard.modalDiscreteInputWorkDiagnosticJoules())
                <= 1.0e-10 * std::max(1.0e-30, std::abs(sumZoneWork)),
        "sum of simultaneous bridge-zone work must equal aggregate plate input work");

    double boardPeak = 0.0;
    for (int sample = 0; sample < 24000; ++sample)
    {
        const auto pressure = board.render(0.0);
        require(std::isfinite(pressure),
            "delayed far-field coupled plate pressure must remain finite");
        boardPeak = std::max(boardPeak, std::abs(pressure));
    }
    require(boardPeak > 1.0e-12,
        "coupled plate excitation must produce nonzero delayed acoustic pressure");
    board.reset();
    require(board.modalDiscreteStorageDiagnosticJoules() == 0.0,
        "coupled plate reset must clear all modal state");

    ModalString invalid;
    p.inharmonicity = -0.1;
    require(!invalid.prepare(p), "negative inharmonicity must be rejected");
    p.inharmonicity = 0.00035;
    p.feltStiffnessNPerM15 = 0.0;
    require(!invalid.prepare(p), "non-positive felt stiffness must be rejected");

    std::cout << "Modal piano validation passed: f1=" << string.fundamentalHz()
              << " Hz, periodicity=" << best << ", contactSamples="
              << string.hammerContactSamples() << ", maxCompression="
              << string.maximumHammerCompressionMetres() << " m, bridge peak="
              << peak << ", coupled-plate pressure peak=" << boardPeak << '\n';
    return 0;
}
