#include "MovingBridgeString.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

using gameand::physics::MovingBridgeString;

namespace
{
void require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(1);
    }
}
}

int main()
{
    MovingBridgeString model;
    MovingBridgeString::Parameters p;
    p.sampleRate = 48000.0;
    p.lengthMetres = 0.3993;
    p.tensionNewtons = 687.7;
    p.linearDensityKgPerMetre = 0.0055;
    p.bendingStiffnessNm2 = 0.00012;
    p.stringLossPerSecond = 0.0;
    p.sigma1MetresSquaredPerSecond = 0.0;
    p.bridgeLossPerSecond = 0.0;
    require(model.prepare(p), "moving-endpoint string must prepare");
    require(model.activeModes() >= 4, "multiple physical string modes must be retained");
    require(model.internalSubsteps() >= 1, "substep count must be positive");

    constexpr double pi = 3.14159265358979323846;
    const auto k = pi / p.lengthMetres;
    const auto expectedFundamental = std::sqrt(
        (p.tensionNewtons * k * k
        + p.bendingStiffnessNm2 * k * k * k * k)
        / p.linearDensityKgPerMetre) / (2.0 * pi);
    require(std::abs(model.modalFrequencyHz(0) - expectedFundamental) < 1.0e-8,
            "first modal frequency must follow the stiff-string dispersion relation");

    model.strike(2.0);
    const auto initialEnergy = model.totalStoredEnergyJoules();
    require(initialEnergy > 0.0 && std::isfinite(initialEnergy),
            "initial hammer kinetic energy must be represented");
    double maximumEnergy = initialEnergy;
    double minimumEnergy = initialEnergy;
    double peakContact = 0.0;
    double peakBridgeVelocity = 0.0;
    for (int i = 0; i < 24000; ++i)
    {
        const auto bridgeVelocity = model.renderOneSample();
        require(std::isfinite(bridgeVelocity), "bridge endpoint velocity must remain finite");
        const auto energy = model.totalStoredEnergyJoules();
        require(std::isfinite(energy) && energy >= 0.0,
                "complete hammer/string/bridge stored energy must remain finite and nonnegative");
        maximumEnergy = std::max(maximumEnergy, energy);
        minimumEnergy = std::min(minimumEnergy, energy);
        peakContact = std::max(peakContact, model.hammerContactForceNewtons());
        peakBridgeVelocity = std::max(peakBridgeVelocity, std::abs(bridgeVelocity));
    }
    const auto relativeEnergyRange = (maximumEnergy - minimumEnergy) / initialEnergy;
    require(peakContact > 0.0, "hammer must transfer energy through unilateral felt contact");
    require(peakBridgeVelocity > 0.0, "string motion must drive the moving bridge endpoint");
    require(relativeEnergyRange < 0.08,
            "lossless moving-endpoint system must keep discrete energy bounded");

    MovingBridgeString damped;
    p.stringLossPerSecond = 0.8;
    p.bridgeLossPerSecond = 1.0;
    require(damped.prepare(p), "damped moving-endpoint string must prepare");
    damped.strike(2.0);
    for (int i = 0; i < 24000; ++i)
        (void) damped.renderOneSample();
    const auto dampedFinalEnergy = damped.totalStoredEnergyJoules();
    require(std::isfinite(dampedFinalEnergy) && dampedFinalEnergy >= 0.0,
            "damped system energy must remain finite");
    require(dampedFinalEnergy < initialEnergy,
            "positive string and bridge losses must remove stored energy");

    std::cout << "Moving bridge string diagnostic (FAILED pending full piano validation): "
              << "f1=" << model.modalFrequencyHz(0)
              << " Hz, modes=" << model.activeModes()
              << ", substeps=" << model.internalSubsteps()
              << ", E0=" << initialEnergy
              << " J, energy-range=" << relativeEnergyRange
              << ", peak-hammer-force=" << peakContact
              << " N, peak-bridge-velocity=" << peakBridgeVelocity
              << " m/s, damped-final-E=" << dampedFinalEnergy << " J\n";
    return 0;
}
