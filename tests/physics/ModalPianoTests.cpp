#include "ModalPiano.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdlib>
#include <iostream>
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
    constexpr double portZoneCentre = 4.5 / 8.0;
    constexpr double portX = 0.10 + 0.80 * portZoneCentre;
    constexpr double portY = 0.12;
    // Neumaier-compensated FP64 reference: MSVC represents long double
    // with the same precision as double, so use compensated accumulation
    // rather than assuming an extended-precision long double implementation.
    double expectedPortDisplacementSum = 0.0;
    double expectedPortDisplacementCompensation = 0.0;
    for (std::size_t mode = 0; mode < portBoard->activeModeCount(); ++mode)
    {
        const auto shape = portBoard->modeShapeAt(mode, portX, portY);
        const auto term = shape * shape / portBoard->modalMassKg(mode);
        const auto next = expectedPortDisplacementSum + term;
        if (std::abs(expectedPortDisplacementSum) >= std::abs(term))
            expectedPortDisplacementCompensation +=
                (expectedPortDisplacementSum - next) + term;
        else
            expectedPortDisplacementCompensation +=
                (term - next) + expectedPortDisplacementSum;
        expectedPortDisplacementSum = next;
    }
    const auto expectedPortDisplacement =
        (expectedPortDisplacementSum + expectedPortDisplacementCompensation)
        * (75.0 / (sr * sr));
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
    const auto expectedPortVelocity = expectedPortDisplacement * sr;
    require(std::abs(actualPortVelocity - expectedPortVelocity)
                <= std::max(1.0e-15, std::abs(expectedPortVelocity) * 1.0e-10),
            "reciprocal bridge velocity must match the compensated full-bank reference");
    portBoard->reset();
    require(portBoard->bridgeDisplacementAt(0.5) == 0.0
            && portBoard->bridgeVelocityAt(0.5) == 0.0,
            "soundboard reset must clear reciprocal bridge port state");

    // Sparse force-zone dispatch must be algebraically equivalent to loading
    // each bridge zone independently. This exercises two distinct force-mask
    // bits, all 1,083 modal recurrences, and the corresponding reciprocal
    // displacement/velocity projections over a nontrivial transient.
    // A bridge port that becomes connected after the board is already moving
    // must report the true q[n]-q[n-1] velocity on its first requested sample.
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
                "first request of a previously unprojected bridge port must recover current and previous modal projections");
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
    // both maps against an independently advanced board, including the
    // force-dependent compliance term; these are the port variables needed
    // for a power-conjugate sample-level course/board interconnection.
    {
        Soundboard mapSource, drivenBoard;
        require(mapSource.prepare(sr) && drivenBoard.prepare(sr),
                "affine port-map boards must prepare");
        mapSource.setDiscreteEnergyLedgerEnabled(true);
        drivenBoard.setDiscreteEnergyLedgerEnabled(true);
        constexpr double mapPosition = 0.56;
        constexpr double secondPosition = 0.31;
        constexpr std::size_t mapZone = 4;
        constexpr std::size_t secondZone = 2;
        constexpr double precedingForce = 13.0;
        constexpr double currentForce = -27.0;
        constexpr double secondCurrentForce = 9.5;
        const std::array<Soundboard*, 2> mapBoards { &mapSource, &drivenBoard };
        for (auto* candidate : mapBoards)
        {
            (void) candidate->bridgeDisplacementAt(mapPosition);
            (void) candidate->bridgeVelocityAt(mapPosition);
            candidate->requestDiscretePortAffineMapAtBridgeZone(mapZone);
            candidate->requestDiscretePortAffineMapAtBridgeZone(secondZone);
            candidate->addBridgeForce(precedingForce, mapPosition);
            (void) candidate->render();
        }

        const auto displacementOffset =
            mapSource.modalMidpointDisplacementOffsetForNextSampleAtBridgeZone(mapZone);
        const auto displacementCompliance =
            mapSource.modalMidpointDisplacementComplianceAtBridgeZones(mapZone, mapZone);
        const auto displacementCrossCompliance =
            mapSource.modalMidpointDisplacementComplianceAtBridgeZones(mapZone, secondZone);
        const auto velocityOffset =
            mapSource.modalDiscretePortVelocityOffsetForNextSampleAtBridgeZoneMetresPerSecond(mapZone);
        const auto velocityCompliance =
            mapSource.modalDiscretePortVelocityComplianceAtBridgeZones(mapZone, mapZone);
        const auto velocityCrossCompliance =
            mapSource.modalDiscretePortVelocityComplianceAtBridgeZones(mapZone, secondZone);
        const auto displacementBefore = drivenBoard.bridgeDisplacementAt(mapPosition);
        (void) drivenBoard.bridgeVelocityAt(mapPosition);
        drivenBoard.addBridgeForce(currentForce, mapPosition);
        drivenBoard.addBridgeForce(secondCurrentForce, secondPosition);
        (void) drivenBoard.render();
        const auto displacementAfter = drivenBoard.bridgeDisplacementAt(mapPosition);
        const auto actualMidpointDisplacement =
            0.5 * (displacementBefore + displacementAfter);
        const auto predictedMidpointDisplacement = displacementOffset
            + displacementCompliance * currentForce
            + displacementCrossCompliance * secondCurrentForce;
        const auto predictedDiscreteVelocity = velocityOffset
            + velocityCompliance * currentForce
            + velocityCrossCompliance * secondCurrentForce;
        const auto actualDiscreteVelocity =
            drivenBoard.modalDiscretePortVelocityAtBridgeZoneMetresPerSecond(mapZone);
        require(std::isfinite(predictedMidpointDisplacement)
                && std::isfinite(predictedDiscreteVelocity)
                && std::abs(actualMidpointDisplacement - predictedMidpointDisplacement)
                    <= std::max(1.0e-18, std::abs(actualMidpointDisplacement) * 2.0e-10)
                && std::abs(actualDiscreteVelocity - predictedDiscreteVelocity)
                    <= std::max(1.0e-12, std::abs(actualDiscreteVelocity) * 2.0e-10),
                "next-sample midpoint displacement and discrete-gradient velocity affine maps must reproduce the full modal recurrence");
    }

    Soundboard board;
    require(board.prepare(sr), "shared soundboard modal bank must prepare");
    // Regression for the explicit Norway-spruce orthotropy prior used by
    // the provisional homogenized board. This is a code/constitutive check,
    // not a measured piano modal-frequency acceptance target.
    require(std::abs(board.modalFrequency(0) - 53.87185) < 0.01,
            "first diagonal product-mode frequency must use the literature-derived orthotropic cross rigidity");
    require(board.modalEnergyDiagnosticJoules() == 0.0,
            "prepared and reset soundboard must begin with zero modal-energy diagnostic");
    const auto initialModalEnergy = board.modalEnergyDiagnosticJoules();
    require(std::isfinite(initialModalEnergy) && initialModalEnergy >= 0.0,
            "soundboard modal-energy diagnostic must be finite and non-negative");
    require(board.modalDiscreteStorageDiagnosticJoules() == 0.0,
            "prepared soundboard must begin with zero recurrence storage");
    require(board.modalDiscreteInputWorkDiagnosticJoules() == 0.0
            && board.modalDiscreteDissipationDiagnosticJoules() == 0.0,
            "prepared soundboard ledger counters must begin at zero");
    (void) board.render(75.0);
    require(board.modalDiscreteInputWorkDiagnosticJoules() == 0.0
            && board.modalDiscreteDissipationDiagnosticJoules() == 0.0,
            "normal soundboard rendering must leave the opt-in ledger disabled");
    board.reset();
    board.setDiscreteEnergyLedgerEnabled(true);
    (void) board.render(75.0);
    const auto excitedModalEnergy = board.modalEnergyDiagnosticJoules();
    require(std::isfinite(excitedModalEnergy) && excitedModalEnergy > initialModalEnergy,
            "a force-driven soundboard must expose positive modal-energy diagnostic");

    // The exact homogeneous recurrence has a positive quadratic storage
    // which contracts by r^2 per free-decay sample for each damped mode.
    // Verify the complete 1,083-mode bank decays without an external load.
    const auto excitedDiscreteStorage = board.modalDiscreteStorageDiagnosticJoules();
    require(std::isfinite(excitedDiscreteStorage) && excitedDiscreteStorage > 0.0,
            "force-driven board must expose positive recurrence-consistent modal storage");
    const auto inputWorkAfterStrike = board.modalDiscreteInputWorkDiagnosticJoules();
    const auto dissipationAfterStrike = board.modalDiscreteDissipationDiagnosticJoules();
    require(std::isfinite(inputWorkAfterStrike) && inputWorkAfterStrike > 0.0,
            "an impulse-like bridge force must add positive discrete modal input work");
    require(std::isfinite(board.modalDiscreteDissipationDiagnosticJoules())
            && board.modalDiscreteDissipationDiagnosticJoules() >= 0.0,
            "modal recurrence dissipation ledger must be finite and non-negative");
    double previousDiscreteStorage = excitedDiscreteStorage;
    for (int sample = 0; sample < 128; ++sample)
    {
        (void) board.render();
        const auto currentDiscreteStorage = board.modalDiscreteStorageDiagnosticJoules();
        require(std::isfinite(currentDiscreteStorage) && currentDiscreteStorage >= 0.0
                && currentDiscreteStorage < previousDiscreteStorage,
                "unforced damped modal recurrence storage must decrease each sample");
        previousDiscreteStorage = currentDiscreteStorage;
    }
    const auto finalDiscreteStorage = board.modalDiscreteStorageDiagnosticJoules();
    const auto cumulativeInputWork = board.modalDiscreteInputWorkDiagnosticJoules();
    const auto cumulativeDissipation = board.modalDiscreteDissipationDiagnosticJoules();
    const auto inputWorkDuringDecay = cumulativeInputWork - inputWorkAfterStrike;
    const auto dissipationDuringDecay = cumulativeDissipation - dissipationAfterStrike;
    const auto ledgerResidual = finalDiscreteStorage - excitedDiscreteStorage
                              - inputWorkDuringDecay + dissipationDuringDecay;
    const auto ledgerScale = std::max({std::abs(finalDiscreteStorage),
        std::abs(excitedDiscreteStorage), std::abs(inputWorkDuringDecay),
        std::abs(dissipationDuringDecay), 1.0e-30});
    require(std::isfinite(cumulativeInputWork) && std::isfinite(cumulativeDissipation)
            && cumulativeDissipation >= dissipationAfterStrike,
            "cumulative modal input and dissipation ledgers must remain finite and monotone");
    require(std::abs(ledgerResidual) <= 1.0e-10 * ledgerScale,
            "discrete modal storage change must equal net recurrence input minus damping loss");
    board.setDiscreteEnergyLedgerEnabled(false);
    (void) board.render();
    require(board.modalDiscreteInputWorkDiagnosticJoules() == 0.0
            && board.modalDiscreteDissipationDiagnosticJoules() == 0.0,
            "disabling the diagnostic ledger must clear and freeze its counters");
    board.reset();
    require(board.modalEnergyDiagnosticJoules() == 0.0,
            "soundboard reset must clear modal energy and its diagnostic");
    require(board.modalDiscreteStorageDiagnosticJoules() == 0.0,
            "soundboard reset must clear recurrence-consistent modal storage");
    require(board.modalDiscreteInputWorkDiagnosticJoules() == 0.0
            && board.modalDiscreteDissipationDiagnosticJoules() == 0.0,
            "soundboard reset must clear cumulative discrete work ledgers");
    for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
        require(board.modalDiscreteInputWorkAtBridgeZoneDiagnosticJoules(zone) == 0.0,
                "soundboard reset must clear every per-zone discrete work ledger");
    // A short deterministic sweep covers all eight spatial ports and their
    // simultaneous cross terms. Check the per-sample power identity directly;
    // 256 samples are sufficient for this algebraic ledger test (not a modal
    // frequency-response or acoustic validation).
    Soundboard multiZoneLedgerBoard;
    require(multiZoneLedgerBoard.prepare(sr),
            "multi-zone discrete-ledger board must prepare");
    multiZoneLedgerBoard.setDiscreteEnergyLedgerEnabled(true);
    constexpr double ledgerPi = 3.1415926535897932384626433832795;
    constexpr int multiZoneSamples = 256;
    std::array<double, Soundboard::bridgeZoneCount> absoluteZoneWork {};
    for (int sample = 0; sample < multiZoneSamples; ++sample)
    {
        const auto time = static_cast<double>(sample) / sr;
        for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
        {
            // Leave a rotating unloaded port in the force vector to exercise
            // exact zero handling while every zone is loaded on other samples.
            if ((static_cast<std::size_t>(sample) + zone) % 9U == 0U)
                continue;
            const auto frequency = 37.0 + 11.0 * static_cast<double>(zone);
            const auto phase = 0.23 * static_cast<double>(zone);
            const auto amplitude = 0.7 + 0.16 * static_cast<double>(zone);
            const auto modulation = std::sin(2.0 * ledgerPi * frequency * time + phase)
                + 0.25 * std::cos(2.0 * ledgerPi * (frequency + 19.0) * time - phase);
            const auto alternating = (sample % 2 == 0) ? 1.0 : -1.0;
            const auto force = alternating * amplitude * modulation;
            const auto position = (static_cast<double>(zone) + 0.5)
                / static_cast<double>(Soundboard::bridgeZoneCount);
            multiZoneLedgerBoard.addBridgeForce(force, position);
        }
        (void) multiZoneLedgerBoard.render();

        double sampleWorkByZones = 0.0;
        double sampleForceVelocityWork = 0.0;
        for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
        {
            const auto force =
                multiZoneLedgerBoard.modalBridgeForceLastSampleAtBridgeZoneNewtons(zone);
            const auto velocity =
                multiZoneLedgerBoard.modalDiscretePortVelocityAtBridgeZoneMetresPerSecond(zone);
            const auto work =
                multiZoneLedgerBoard.modalDiscreteInputWorkLastSampleAtBridgeZoneJoules(zone);
            require(std::isfinite(force) && std::isfinite(velocity) && std::isfinite(work),
                    "per-sample discrete bridge-port values must remain finite");
            sampleWorkByZones += work;
            sampleForceVelocityWork += force * velocity / sr;
            absoluteZoneWork[zone] += std::abs(work);
            if (force == 0.0)
                require(velocity == 0.0 && work == 0.0,
                        "an unloaded bridge zone must have zero discrete work and port velocity");
            else
            {
                const auto zoneReconstructedWork = force * velocity / sr;
                const auto zoneScale = std::max({std::abs(work),
                    std::abs(zoneReconstructedWork), 1.0e-30});
                require(std::abs(zoneReconstructedWork - work) <= 1.0e-11 * zoneScale,
                        "each zone's force and discrete port velocity must reconstruct its exact work");
            }
        }
        const auto sampleResidual = sampleForceVelocityWork - sampleWorkByZones;
        const auto sampleScale = std::max({std::abs(sampleForceVelocityWork),
            std::abs(sampleWorkByZones), 1.0e-30});
        require(std::abs(sampleResidual) <= 1.0e-11 * sampleScale,
                "all eight discrete bridge ports must reconstruct sample input work");
    }

    // The discrete-gradient port velocity is affine in the complete force
    // vector when the pre-step modal state is fixed: each zone's exact work
    // contains a term linear in its force and a quadratic cross-force term;
    // division by that zone's force leaves an affine function under uniform
    // scaling of all simultaneously loaded zones. This is the algebraic
    // property needed by a future implicit multi-zone port solve.
    std::array<Soundboard, 3> affineBoards;
    for (auto& affineBoard : affineBoards)
    {
        require(affineBoard.prepare(sr),
                "force-affinity reference board must prepare");
        affineBoard.setDiscreteEnergyLedgerEnabled(true);
        for (int sample = 0; sample < 64; ++sample)
        {
            const auto time = static_cast<double>(sample) / sr;
            for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
            {
                const auto frequency = 41.0 + 13.0 * static_cast<double>(zone);
                const auto phase = 0.17 * static_cast<double>(zone);
                const auto force = 0.35 + 0.11 * std::sin(
                    2.0 * ledgerPi * frequency * time + phase);
                const auto position = (static_cast<double>(zone) + 0.5)
                    / static_cast<double>(Soundboard::bridgeZoneCount);
                affineBoard.addBridgeForce(force, position);
            }
            (void) affineBoard.render();
        }
    }
    std::array<std::array<double, Soundboard::bridgeZoneCount>, 3>
        affinePortVelocities {};
    for (std::size_t boardIndex = 0; boardIndex < affineBoards.size(); ++boardIndex)
    {
        const auto scale = static_cast<double>(boardIndex + 1);
        for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
        {
            const auto baseForce = 0.4 + 0.09 * static_cast<double>(zone);
            const auto position = (static_cast<double>(zone) + 0.5)
                / static_cast<double>(Soundboard::bridgeZoneCount);
            affineBoards[boardIndex].addBridgeForce(scale * baseForce, position);
        }
        (void) affineBoards[boardIndex].render();
        for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
            affinePortVelocities[boardIndex][zone] =
                affineBoards[boardIndex]
                    .modalDiscretePortVelocityAtBridgeZoneMetresPerSecond(zone);
    }
    double maximumForceAffinityResidual = 0.0;
    for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
    {
        const auto firstDifference = affinePortVelocities[1][zone]
            - affinePortVelocities[0][zone];
        const auto secondDifference = affinePortVelocities[2][zone]
            - affinePortVelocities[1][zone];
        const auto residual = secondDifference - firstDifference;
        maximumForceAffinityResidual = std::max(maximumForceAffinityResidual,
            std::abs(residual));
        const auto scale = std::max({std::abs(firstDifference),
            std::abs(secondDifference), 1.0e-12});
        require(std::abs(residual) <= 2.0e-10 * scale + 1.0e-14,
                "fixed-state discrete port velocity must be affine under uniform multi-zone force scaling");
    }
    std::cout << "Eight-zone fixed-state force-affinity probe: max-residual="
              << maximumForceAffinityResidual << " m/s\n";

    // The exact affine coefficients must reconstruct every force-conjugate
    // port velocity, not merely demonstrate affine behavior under scaling.
    // Use the final 3x board, whose eight force zones are all nonzero.
    double maximumAffineMapResidual = 0.0;
    double maximumComplianceAsymmetry = 0.0;
    for (std::size_t row = 0; row < Soundboard::bridgeZoneCount; ++row)
    {
        double predictedVelocity = affineBoards[2]
            .modalDiscretePortVelocityOffsetAtBridgeZoneMetresPerSecond(row);
        for (std::size_t column = 0; column < Soundboard::bridgeZoneCount; ++column)
        {
            const auto compliance = affineBoards[2]
                .modalDiscretePortVelocityComplianceAtBridgeZones(row, column);
            const auto reciprocal = affineBoards[2]
                .modalDiscretePortVelocityComplianceAtBridgeZones(column, row);
            maximumComplianceAsymmetry = std::max(maximumComplianceAsymmetry,
                std::abs(compliance - reciprocal));
            const auto force = affineBoards[2]
                .modalBridgeForceLastSampleAtBridgeZoneNewtons(column);
            predictedVelocity += compliance * force;
        }
        const auto actualVelocity = affineBoards[2]
            .modalDiscretePortVelocityAtBridgeZoneMetresPerSecond(row);
        const auto residual = predictedVelocity - actualVelocity;
        maximumAffineMapResidual = std::max(maximumAffineMapResidual,
            std::abs(residual));
        const auto scale = std::max({std::abs(predictedVelocity),
            std::abs(actualVelocity), 1.0e-12});
        require(std::abs(residual) <= 2.0e-10 * scale + 2.0e-13,
                "precomputed eight-zone affine port map must reconstruct exact recurrence port velocity");
    }
    require(maximumComplianceAsymmetry <= 1.0e-12,
            "discrete port velocity compliance matrix must be symmetric");
    constexpr std::array<double, Soundboard::bridgeZoneCount> complianceProbe {
        0.7, -0.4, 0.2, -0.9, 0.3, 0.8, -0.1, 0.5
    };
    double complianceQuadraticForm = 0.0;
    double complianceProbeNormSquared = 0.0;
    for (std::size_t row = 0; row < Soundboard::bridgeZoneCount; ++row)
    {
        complianceProbeNormSquared += complianceProbe[row] * complianceProbe[row];
        for (std::size_t column = 0; column < Soundboard::bridgeZoneCount; ++column)
            complianceQuadraticForm += complianceProbe[row]
                * affineBoards[2].modalDiscretePortVelocityComplianceAtBridgeZones(
                    row, column) * complianceProbe[column];
    }
    require(complianceQuadraticForm >= -1.0e-12 * complianceProbeNormSquared,
            "discrete port velocity compliance matrix must be positive semidefinite");
    std::cout << "Eight-zone affine port map: max-reconstruction-residual="
              << maximumAffineMapResidual
              << " m/s, max-compliance-asymmetry="
              << maximumComplianceAsymmetry << " m/s/N\n";

    const auto multiZoneStorage = multiZoneLedgerBoard.modalDiscreteStorageDiagnosticJoules();
    const auto multiZoneInput = multiZoneLedgerBoard.modalDiscreteInputWorkDiagnosticJoules();
    const auto multiZoneDissipation =
        multiZoneLedgerBoard.modalDiscreteDissipationDiagnosticJoules();
    const auto multiZoneResidual = multiZoneStorage - multiZoneInput
                                 + multiZoneDissipation;
    const auto multiZoneScale = std::max({std::abs(multiZoneStorage),
        std::abs(multiZoneInput), std::abs(multiZoneDissipation), 1.0e-30});
    double multiZoneInputByZones = 0.0;
    for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
    {
        const auto zoneWork =
            multiZoneLedgerBoard.modalDiscreteInputWorkAtBridgeZoneDiagnosticJoules(zone);
        require(std::isfinite(zoneWork) && absoluteZoneWork[zone] > 0.0,
                "every bridge zone must contribute finite nonzero work during the sweep");
        multiZoneInputByZones += zoneWork;
    }
    const auto multiZonePortResidual = multiZoneInputByZones - multiZoneInput;
    const auto multiZonePortScale = std::max({std::abs(multiZoneInputByZones),
        std::abs(multiZoneInput), 1.0e-30});
    require(std::isfinite(multiZoneStorage) && multiZoneStorage > 0.0
            && std::isfinite(multiZoneInput)
            && std::isfinite(multiZoneDissipation) && multiZoneDissipation >= 0.0
            && std::abs(multiZoneResidual) <= 1.0e-10 * multiZoneScale,
            "eight-zone forced soundboard recurrence ledger must close at FP64 tolerance");
    require(std::abs(multiZonePortResidual) <= 1.0e-10 * multiZonePortScale,
            "sum of spatial bridge-zone work ledgers must reproduce aggregate discrete input work");
    require(multiZoneLedgerBoard
                .modalDiscretePortVelocityAtBridgeZoneMetresPerSecond(
                    Soundboard::bridgeZoneCount) == 0.0,
            "out-of-range discrete bridge-port velocity query must return zero");

    std::cout << "Eight-zone discrete bridge-port sweep: samples=" << multiZoneSamples
              << ", storage=" << multiZoneStorage << " J, input=" << multiZoneInput
              << " J, zone-input-sum=" << multiZoneInputByZones
              << " J, port-residual=" << multiZonePortResidual
              << " J, dissipation=" << multiZoneDissipation
              << " J, residual=" << multiZoneResidual << " J\n";
    require(multiZoneLedgerBoard.prepare(sr),
            "multi-zone ledger board must re-prepare after its work regression");
    require(multiZoneLedgerBoard.modalDiscreteInputWorkDiagnosticJoules() == 0.0,
            "soundboard prepare must clear aggregate discrete input work");
    for (std::size_t zone = 0; zone < Soundboard::bridgeZoneCount; ++zone)
        require(multiZoneLedgerBoard
                    .modalDiscreteInputWorkAtBridgeZoneDiagnosticJoules(zone) == 0.0
                && multiZoneLedgerBoard
                    .modalDiscreteInputWorkLastSampleAtBridgeZoneJoules(zone) == 0.0
                && multiZoneLedgerBoard
                    .modalDiscretePortVelocityAtBridgeZoneMetresPerSecond(zone) == 0.0
                && multiZoneLedgerBoard
                    .modalBridgeForceLastSampleAtBridgeZoneNewtons(zone) == 0.0,
                "soundboard prepare must clear cumulative and last-sample bridge-port diagnostics");

    require(board.modalFrequency(0) > 40.0 && board.modalFrequency(0) < 70.0,
            "lowest soundboard frequency must come from the diagonal clamped-beam product approximation");
    require(board.modalFrequency(11) > board.modalFrequency(0),
            "soundboard diagonal product-mode frequencies must increase");

    require(board.activeModeCount() == Soundboard::modeCount,
            "diagonal product approximation must retain the complete 1083-state bank");
    require(board.modalFrequency(Soundboard::modeCount - 1) < 20000.0,
            "highest retained soundboard mode must remain below the 20 kHz model limit");
    for (std::size_t i = 1; i < board.activeModeCount(); ++i)
        require(board.modalFrequency(i) >= board.modalFrequency(i - 1),
                "soundboard modal bank must be sorted by increasing frequency");

    // Suzuki (1986), p. 1576: first-mode loss factor 0.064 and higher modes
    // approximately 0.02-0.03 for a Steinway Model L board with rim and brace.
    require(std::abs(board.modalLossFactor(0) - 0.064) < 1.0e-12,
            "first soundboard mode must use the measured first-mode loss-factor prior");
    require(std::abs(board.modalLossFactor(1) - 0.025) < 1.0e-12
            && board.modalLossFactor(1) >= 0.02 && board.modalLossFactor(1) <= 0.03,
            "higher soundboard modes must use the measured 0.02-0.03 loss-factor range");
    const auto expectedFirstT60 = std::log(1000.0)
        / (0.5 * board.modalLossFactor(0) * 2.0 * 3.14159265358979323846
            * board.modalFrequency(0));
    require(std::abs(board.modalT60Seconds(0) - expectedFirstT60) < 1.0e-12,
            "soundboard T60 must follow the modal loss-factor recurrence");
    require(board.modalT60Seconds(1) > 0.0,
            "higher-mode T60 must be finite and positive");

    // The clamped-beam product basis must satisfy zero displacement at both board
    // edges, and the same spatial function is used by bridge drive, mobility
    // and Rayleigh radiation.
    const auto leftEdge = board.modeShapeAt(0, 0.0, 0.5);
    const auto rightEdge = board.modeShapeAt(0, 1.0, 0.5);
    const auto centreShape = board.modeShapeAt(0, 0.5, 0.5);
    require(std::abs(leftEdge) < 1.0e-10 && std::abs(rightEdge) < 1.0e-10,
            "clamped soundboard mode must have zero displacement at both x edges");
    const auto leftSlope = std::abs(board.modeShapeAt(0, 1.0e-4, 0.5)) / 1.0e-4;
    const auto rightSlope = std::abs(board.modeShapeAt(0, 1.0 - 1.0e-4, 0.5)) / 1.0e-4;
    require(leftSlope < 0.01 && rightSlope < 0.01,
            "clamped soundboard mode must have near-zero slope at both x edges");
    require(centreShape > 0.9,
            "peak-normalized first clamped mode must be present at the board centre");
    require(std::abs(board.modeShapeAt(0, 0.5, 0.0)) < 1.0e-10
            && std::abs(board.modeShapeAt(0, 0.5, 1.0)) < 1.0e-10,
            "clamped soundboard mode must have zero displacement at both y edges");
    // The receiver is in the front half-space of a baffled board. Recompute
    // the first mode's Rayleigh integral independently so an arbitrary
    // rear-face cancellation term cannot silently attenuate the output.
    const auto firstModeFrequency = board.modalFrequency(0);
    const auto firstModeOmega = 2.0 * 3.14159265358979323846 * firstModeFrequency;
    constexpr double boardLength = 1.70, boardWidth = 1.30;
    constexpr double micX = 0.85, micY = 0.65, micZ = 1.50;
    constexpr double rhoAir = 1.20, soundSpeed = 343.0;
    const auto gridX = static_cast<std::size_t>(std::ceil(boardLength / 0.015));
    const auto gridY = static_cast<std::size_t>(std::ceil(boardWidth / 0.015));
    const auto dx = boardLength / static_cast<double>(gridX);
    const auto dy = boardWidth / static_cast<double>(gridY);
    const auto waveNumber = firstModeOmega / soundSpeed;
    double expectedReal = 0.0, expectedImag = 0.0;
    for (std::size_t iy = 0; iy < gridY; ++iy)
    {
        const auto y = (static_cast<double>(iy) + 0.5) * dy;
        for (std::size_t ix = 0; ix < gridX; ++ix)
        {
            const auto x = (static_cast<double>(ix) + 0.5) * dx;
            const auto radius = std::sqrt((x - micX) * (x - micX)
                + (y - micY) * (y - micY) + micZ * micZ);
            const auto phase = waveNumber * radius;
            const auto shape = board.modeShapeAt(0, x / boardLength, y / boardWidth);
            const auto scale = shape * dx * dy / radius;
            expectedReal += scale * std::sin(phase);
            expectedImag += scale * std::cos(phase);
        }
    }
    // i * rho * omega / (2*pi) multiplies the complex outgoing-wave integral.
    const auto radiationScale = rhoAir * firstModeOmega
        / (2.0 * 3.14159265358979323846);
    const Soundboard::RadiationTransfer expectedTransfer {
        radiationScale * expectedReal, radiationScale * expectedImag
    };
    const auto actualTransfer = board.radiationTransferForMode(0);
    const auto transferError = std::hypot(actualTransfer.real - expectedTransfer.real,
                                           actualTransfer.imag - expectedTransfer.imag);
    const auto transferMagnitude = std::hypot(expectedTransfer.real, expectedTransfer.imag);
    require(transferMagnitude > 0.0 && transferError < transferMagnitude * 1.0e-9,
            "modal radiation transfer must equal the baffled front-face Rayleigh integral");

    constexpr double mobilityPi = 3.1415926535897932384626433832795;
    constexpr double mobilityX = 0.5, mobilityY = 0.12;
    const auto firstModeMobility = board.mobilityAt(
        mobilityX, mobilityY, board.modalFrequency(0));
    require(firstModeMobility.conductanceSecondsPerKg > 0.0
            && std::isfinite(firstModeMobility.susceptanceSecondsPerKg),
            "driving-point mobility at a retained mode must be passive and finite");

    // Independently reconstruct the full complex point mobility using each
    // prepared mode's own modal mass and loss factor. This ensures the
    // frequency-domain diagnostic is the response of the time-domain bank,
    // rather than a second bank with a hard-coded common damping value.
    const auto mobilityOmega = 2.0 * mobilityPi * board.modalFrequency(0);
    std::complex<double> expectedMobility {};
    for (std::size_t i = 0; i < board.activeModeCount(); ++i)
    {
        const auto modeOmega = 2.0 * mobilityPi * board.modalFrequency(i);
        const auto shape = board.modeShapeAt(i, mobilityX, mobilityY);
        const auto denominator = std::complex<double>(
            modeOmega * modeOmega - mobilityOmega * mobilityOmega,
            board.modalLossFactor(i) * modeOmega * mobilityOmega);
        expectedMobility += std::complex<double>(0.0, mobilityOmega) * shape * shape
            / (board.modalMassKg(i) * denominator);
    }
    const std::complex<double> actualMobility(
        firstModeMobility.conductanceSecondsPerKg,
        firstModeMobility.susceptanceSecondsPerKg);
    require(std::abs(actualMobility - expectedMobility)
                < std::abs(expectedMobility) * 1.0e-11,
            "frequency-domain mobility must use the time-domain modal masses and per-mode loss factors");

    // The same bridge force at two different key positions must excite different
    // spatial mode mixtures; a position-independent bell bank cannot pass this.
    Soundboard bassPositionBoard, treblePositionBoard;
    require(bassPositionBoard.prepare(sr) && treblePositionBoard.prepare(sr),
            "spatial comparison soundboards must prepare");
    bassPositionBoard.addBridgeForce(100.0, 0.05);
    // Use a non-mirrored position: the plate model is symmetric, so x and
    // 1-x are physically equivalent for its odd spatial modes.
    treblePositionBoard.addBridgeForce(100.0, 0.70);
    double spatialDifference = 0.0;
    for (int i = 0; i < 6000; ++i)
    {
        const auto bassOut = bassPositionBoard.render();
        const auto trebleOut = treblePositionBoard.render();
        spatialDifference = std::max(spatialDifference, std::abs(bassOut - trebleOut));
    }
    require(spatialDifference > 1.0e-10,
            "bridge position must change the radiated soundboard modal mixture");
    double boardPeak = 0.0;
    for (const auto force : bridgeForce)
    {
        const auto out = board.render(force);
        require(std::isfinite(out), "soundboard radiation proxy must remain finite");
        boardPeak = std::max(boardPeak, std::abs(out));
    }
    require(boardPeak > 1.0e-12, "bridge force must excite soundboard modes");

    board.reset();
    for (int i = 0; i < 2048; ++i)
        require(std::abs(board.render(0.0)) < 1.0e-15,
                "reset soundboard must return to silence");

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
              << peak << ", soundboard peak=" << boardPeak << '\n';
    // Keep the literature datasets separate: Suzuki's Model L board and
    // Corradi et al.'s Fazioli F278 at manufacturing stage 3 are different
    // instruments/configurations. These are context and validation targets,
    // not interchangeable per-mode calibration pairs for this generic board.
    constexpr std::array<double, 6> suzukiModelLHz {
        49.7, 76.5, 85.3, 116.1, 135.6, 161.1
    };
    constexpr std::array<double, 6> fazioliF278Stage3Hz {
        43.1, 46.0, 60.8, 65.7, 75.7, 81.3
    };
    std::cout << "LITERATURE CONTEXT ONLY: Suzuki 1986 Model L board with rim, "
              << "without strings/cast-iron frame, first six Hz=";
    for (std::size_t i = 0; i < suzukiModelLHz.size(); ++i)
        std::cout << suzukiModelLHz[i] << (i + 1 == suzukiModelLHz.size() ? '\n' : ',');
    std::cout << "LITERATURE CONTEXT ONLY: Corradi et al. 2017 Fazioli F278, "
              << "stage 3 assembled on frame, first six Hz=";
    for (std::size_t i = 0; i < fazioliF278Stage3Hz.size(); ++i)
        std::cout << fazioliF278Stage3Hz[i]
                  << (i + 1 == fazioliF278Stage3Hz.size() ? '\n' : ',');
    std::cout << "CURRENT DIAGONAL CLAMPED-BEAM PRODUCT APPROXIMATION first six Hz=";
    for (std::size_t i = 0; i < 6; ++i)
        std::cout << board.modalFrequency(i) << (i == 5 ? '\n' : ',');
    std::cout << "NOTE: literature frequencies are not one-to-one fit targets; "
              << "instrument geometry, manufacturing stage, mode shapes and bridge residues differ.\n";
    std::cout << "Soundboard loss factors: first=" << board.modalLossFactor(0)
              << ", higher=" << board.modalLossFactor(1)
              << ", first-T60=" << board.modalT60Seconds(0) << " s\n";
    return 0;
}
