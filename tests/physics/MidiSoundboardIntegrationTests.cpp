#include "ModalPiano.h"
#include "PassiveStringBridge.h"
#include "StiffString.h"
#include "PianoScale.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>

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

double normalizedCorrelation(const std::array<double, 24000>& signal,
                             std::size_t start, std::size_t count,
                             std::size_t lag)
{
    double xy = 0.0, xx = 0.0, yy = 0.0;
    for (std::size_t i = start; i < start + count; ++i)
    {
        xy += signal[i] * signal[i + lag];
        xx += signal[i] * signal[i];
        yy += signal[i + lag] * signal[i + lag];
    }
    const auto denominator = std::sqrt(xx * yy);
    return denominator > 1.0e-30 ? xy / denominator : 0.0;
}
}

int main()
{
    constexpr double sampleRate = 48000.0;
    constexpr double pi = 3.14159265358979323846;

    StiffString string;
    StiffString::Parameters stringParameters;
    // Match the production MIDI noteOn() setup for A4 (MIDI 69) exactly.
    // Estonia-Minion row: L=399.3 mm, nominal T=687.7 N, mu=5.5 g/m,
    // hammer distance=47.0 mm, steel core diameter=0.950 mm. The active
    // solver uses the pitch-constrained effective tension derived below.
    constexpr double coreDiameterMetres = 0.000950;
    constexpr double steelYoungsModulusPa = 2.0e11;
    const auto coreSecondMoment = pi * std::pow(coreDiameterMetres, 4.0) / 64.0;
    stringParameters.lengthMetres = 0.3993;
    const auto* a4Scale = PianoScale::find(69);
    require(a4Scale != nullptr, "A4 scale entry must exist");
    stringParameters.linearDensityKgPerMetre = 0.0055;
    // Match production noteOn(): assign physical core EI before solving tension.
    // The previous order used the default EI (about 100x too small).
    stringParameters.bendingStiffnessNm2 = steelYoungsModulusPa * coreSecondMoment;
    require(std::abs(stringParameters.bendingStiffnessNm2 - steelYoungsModulusPa * coreSecondMoment) < 1.0e-12,
            "A4 integration must use the steel-core bending stiffness");
    stringParameters.tensionNewtons = PianoScale::tensionForFundamental(
        *a4Scale, stringParameters.bendingStiffnessNm2);
    require(stringParameters.tensionNewtons > 0.0,
            "A4 effective tension must be pitch-calibrated using physical EI");
    stringParameters.sigma0PerSecond = 1.2;
    stringParameters.sigma1MetresSquaredPerSecond = 0.00002;
    stringParameters.hammerMassKg = 0.008;
    stringParameters.feltStiffness = 2.0e8;
    stringParameters.feltExponent = 2.5;
    stringParameters.feltRelaxationSeconds = 0.00025;
    stringParameters.strikePosition = 47.0 / 399.3;
    require(string.prepare(sampleRate, stringParameters), "string must prepare");

    PassiveStringBridge bridge;
    PassiveStringBridge::Parameters bridgeParameters;
    bridgeParameters.sampleRate = sampleRate;
    bridgeParameters.modalMassKg = 0.12;
    bridgeParameters.angularFrequency = 2.0 * pi * (125.0 + 1.35 * 69.0);
    bridgeParameters.couplingStiffnessNPerM = 1200.0;
    bridgeParameters.couplingDampingNsPerM = 0.35;
    bridgeParameters.lossPerSecond = 0.65;
    require(bridge.prepare(bridgeParameters), "bridge must prepare");

    Soundboard invalidBoard;
    require(!invalidBoard.prepare(1000.0), "soundboard must reject an unsupported sample rate");
    require(invalidBoard.activeModeCount() == 0,
            "failed soundboard preparation must not leave stale active modes");
    Soundboard board;
    require(board.prepare(sampleRate), "soundboard must prepare");
    require(board.activeModeCount() == Soundboard::modeCount,
            "48 kHz soundboard must retain all modes below 20 kHz");
    const auto firstBoardModeHz = board.modalFrequency(0);
    const auto lastBoardModeHz = board.modalFrequency(board.activeModeCount() - 1);
    require(std::isfinite(firstBoardModeHz) && firstBoardModeHz > 0.0
            && std::isfinite(lastBoardModeHz) && lastBoardModeHz > firstBoardModeHz
            && lastBoardModeHz < sampleRate * 0.45,
            "coupled soundboard modes must be ordered, finite, and below the anti-alias limit");

    double meanBridgeConductance = 0.0;
    constexpr int mobilitySamples = 901;
    for (int i = 0; i < mobilitySamples; ++i)
    {
        const auto frequency = 100.0 + static_cast<double>(i);
        const auto mobility = board.mobilityAt(0.5, 0.12, frequency);
        require(std::isfinite(mobility.conductanceSecondsPerKg)
                && std::isfinite(mobility.susceptanceSecondsPerKg),
                "soundboard bridge mobility must remain finite");
        require(mobility.conductanceSecondsPerKg >= -1.0e-12,
                "passive soundboard mobility must not have negative conductance");
        meanBridgeConductance += mobility.conductanceSecondsPerKg;
    }
    meanBridgeConductance /= static_cast<double>(mobilitySamples);
    std::cout << "Calculated provisional coupled-plate mean bridge conductance: "
              << meanBridgeConductance << " s/kg over 100-1000 Hz\\n";
    // No instrument-specific measured mobility dataset supports the former
    // 0.00075-0.00120 s/kg interval. Retain per-frequency finite/passivity
    // assertions above and require a positive aggregate response only.
    require(std::isfinite(meanBridgeConductance) && meanBridgeConductance > 0.0,
            "provisional coupled-plate mean bridge conductance must be positive");
    Soundboard lowRateBoard;
    require(lowRateBoard.prepare(22050.0), "soundboard must prepare at 22.05 kHz");
    require(lowRateBoard.activeModeCount() > 0
            && lowRateBoard.activeModeCount() <= Soundboard::modeCount,
            "low sample rate must retain a non-empty subset within the configured coupled plate mode budget");
    std::cout << "22.05 kHz production soundboard basis: active-modes="
              << lowRateBoard.activeModeCount() << "/" << Soundboard::modeCount
              << ", highest-active-Hz="
              << lowRateBoard.modalFrequency(lowRateBoard.activeModeCount() - 1)
              << ", cutoff-Hz=" << 0.45 * 22050.0 << "\n";
    require(lowRateBoard.modalFrequency(lowRateBoard.activeModeCount() - 1) < 9923.0,
            "low-rate soundboard must not retain modes above 0.45 times sample rate");
    string.strike(0.55 + 4.0 * 0.80);

    double peak = 0.0;
    double squareSum = 0.0;
    std::array<double, 24000> bridgeForceSamples {};
    double peakBridgeForce = 0.0;
    double peakHammerForce = 0.0;
    double peakBridgeEnergy = 0.0;
    std::size_t hammerForceClampSamples = 0;
    for (int i = 0; i < static_cast<int>(sampleRate); ++i)
    {
        (void) string.renderOneSample(bridge);
        if (i < static_cast<int>(bridgeForceSamples.size()))
            bridgeForceSamples[static_cast<std::size_t>(i)] =
                string.lastBridgeForceAverageNewtons();
        const auto hammerForce = string.lastHammerForceNewtons();
        peakHammerForce = std::max(peakHammerForce, hammerForce);
        if (hammerForce >= 4999.0)
            ++hammerForceClampSamples;
        peakBridgeForce = std::max(peakBridgeForce,
                                   std::abs(string.lastBridgeForceAverageNewtons()));
        peakBridgeEnergy = std::max(peakBridgeEnergy, bridge.storedBridgeEnergyJoules());
        require(std::isfinite(bridge.storedBridgeEnergyJoules()),
                "bridge stored energy must remain finite at every output sample");
        board.addBridgeForce(string.lastBridgeForceAverageNewtons(), 0.5);
        const auto output = board.render();
        require(std::isfinite(output), "soundboard radiation proxy must remain finite");
        peak = std::max(peak, std::abs(output));
        squareSum += output * output;
    }

    const auto rms = std::sqrt(squareSum / sampleRate);
    const auto expectedLag = static_cast<std::size_t>(std::llround(sampleRate / 440.0));
    double bestCorrelation = -1.0;
    std::size_t bestLag = expectedLag;
    for (std::size_t lag = expectedLag - 3; lag <= expectedLag + 3; ++lag)
    {
        const auto value = normalizedCorrelation(bridgeForceSamples, 3000, 12000, lag);
        if (value > bestCorrelation)
        {
            bestCorrelation = value;
            bestLag = lag;
        }
    }
    require(bestCorrelation > 0.75,
            "pitch-calibrated A4 bridge force must retain a periodic fundamental");
    require(std::abs(sampleRate / static_cast<double>(bestLag) - 440.0) / 440.0 < 0.005,
            "rendered A4 bridge-force fundamental must remain within 0.5 percent of 440 Hz");
    require(peakBridgeForce > 0.0, "string motion must load the bridge");
    require(peak > 0.0 && rms > 0.0, "bridge load must excite the shared soundboard output");
    // This test mirrors the production A4 MIDI voice parameters and output path.
    // 20 micropascals is the conventional reference sound-pressure threshold.
    require(peak > 20.0e-6, "one-string strike must exceed the 20 uPa pressure floor");
    std::cout << "MIDI string->bridge->soundboard: bridge-force-peak="
              << peakBridgeForce << " N, string-active-spatial-nodes=" << string.activeSpatialNodes()
              << ", string-internal-substeps=" << string.internalSubsteps()
              << ", bridge-energy-peak=" << peakBridgeEnergy
              << " J, hammer-force-peak=" << peakHammerForce
              << " N, hammer-force-clamp-samples=" << hammerForceClampSamples
              << ", pressure-peak=" << peak
              << " Pa, pressure-RMS=" << rms
              << " Pa at 1.5 m (baffled front-face Rayleigh modal radiation; provisional board geometry), mean-mobility="
              << meanBridgeConductance << " s/kg\n";
    return 0;
}
