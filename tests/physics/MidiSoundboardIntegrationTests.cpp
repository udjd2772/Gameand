#include "ModalPiano.h"
#include "PassiveStringBridge.h"
#include "StiffString.h"

#include <algorithm>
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
}

int main()
{
    constexpr double sampleRate = 48000.0;
    constexpr double pi = 3.14159265358979323846;

    StiffString string;
    StiffString::Parameters stringParameters;
    stringParameters.lengthMetres = 0.3993;
    stringParameters.tensionNewtons = 687.7;
    stringParameters.linearDensityKgPerMetre = 0.0055;
    stringParameters.bendingStiffnessNm2 = 1.0e-5;
    stringParameters.strikePosition = 0.13;
    require(string.prepare(sampleRate, stringParameters), "string must prepare");

    PassiveStringBridge bridge;
    PassiveStringBridge::Parameters bridgeParameters;
    bridgeParameters.sampleRate = sampleRate;
    bridgeParameters.modalMassKg = 0.12;
    bridgeParameters.angularFrequency = 2.0 * pi * 206.0;
    bridgeParameters.couplingStiffnessNPerM = 1200.0;
    bridgeParameters.couplingDampingNsPerM = 0.35;
    bridgeParameters.lossPerSecond = 0.65;
    require(bridge.prepare(bridgeParameters), "bridge must prepare");

    Soundboard board;
    require(board.prepare(sampleRate), "soundboard must prepare");
    string.strike(2.0);

    double peak = 0.0;
    double squareSum = 0.0;
    double peakBridgeForce = 0.0;
    for (int i = 0; i < static_cast<int>(sampleRate); ++i)
    {
        const auto reaction = bridge.reactionForce(
            string.bridgePickupDisplacementMetres(),
            string.bridgePickupVelocityMetresPerSecond());
        (void) string.renderOneSample(reaction);
        peakBridgeForce = std::max(peakBridgeForce,
                                   std::abs(bridge.forceOnBridgeNewtons()));
        board.addBridgeForce(bridge.forceOnBridgeNewtons(), 0.5);
        const auto output = board.render();
        require(std::isfinite(output), "soundboard radiation proxy must remain finite");
        peak = std::max(peak, std::abs(output));
        squareSum += output * output;
    }

    const auto rms = std::sqrt(squareSum / sampleRate);
    require(peakBridgeForce > 0.0, "string motion must load the bridge");
    require(peak > 0.0 && rms > 0.0, "bridge load must excite the shared soundboard output");
    // Output is now far-field acoustic pressure at a 1 m reference distance.
    // 20 micropascals is the conventional reference sound-pressure threshold.
    require(peak > 20.0e-6, "one-string strike must exceed the 20 uPa pressure floor");
    std::cout << "MIDI string->bridge->soundboard: bridge-force-peak="
              << peakBridgeForce << " N, pressure-peak=" << peak
              << " Pa, pressure-RMS=" << rms
              << " Pa at 1 m (reduced far-field monopole model; provisional board data)\n";
    return 0;
}
