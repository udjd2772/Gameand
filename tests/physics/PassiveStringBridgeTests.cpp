#include "PassiveStringBridge.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

using gameand::physics::PassiveStringBridge;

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
    PassiveStringBridge::Parameters p;
    p.sampleRate = sampleRate;
    p.stringModalMassKg = 0.012;
    p.stringAngularFrequency = 2.0 * 3.14159265358979323846 * 220.0;
    p.bridgeModalMassKg = 0.25;
    p.bridgeAngularFrequency = 2.0 * 3.14159265358979323846 * 175.0;
    p.couplingStiffnessNPerM = 1800.0;
    p.couplingDampingNsPerM = 0.0;
    p.stringLossPerSecond = 0.0;
    p.bridgeLossPerSecond = 0.0;

    PassiveStringBridge lossless;
    require(lossless.prepare(p), "lossless coupled model must prepare");
    for (int i = 0; i < 2400; ++i)
        (void) lossless.renderOneSample(i == 0 ? 0.1 : 0.0);

    const auto initialEnergy = lossless.storedEnergyJoules();
    require(initialEnergy > 0.0, "string impulse must inject finite mechanical energy");
    double minimumEnergy = initialEnergy;
    double maximumEnergy = initialEnergy;
    for (int i = 0; i < 48000 * 5; ++i)
    {
        const auto output = lossless.renderOneSample();
        require(std::isfinite(output), "bridge velocity must remain finite");
        const auto energy = lossless.storedEnergyJoules();
        require(std::isfinite(energy) && energy >= 0.0, "stored energy must remain non-negative");
        minimumEnergy = std::min(minimumEnergy, energy);
        maximumEnergy = std::max(maximumEnergy, energy);
    }
    require(minimumEnergy > initialEnergy * 0.90,
            "lossless coupling must not numerically drain mechanical energy");
    require(maximumEnergy < initialEnergy * 1.10,
            "lossless coupling must not numerically create mechanical energy");

    p.couplingDampingNsPerM = 0.8;
    p.stringLossPerSecond = 0.4;
    p.bridgeLossPerSecond = 0.8;
    PassiveStringBridge damped;
    require(damped.prepare(p), "damped coupled model must prepare");
    for (int i = 0; i < 2400; ++i)
        (void) damped.renderOneSample(i == 0 ? 0.1 : 0.0);
    const auto dampedStart = damped.storedEnergyJoules();
    for (int i = 0; i < 48000 * 4; ++i)
        (void) damped.renderOneSample();
    require(damped.storedEnergyJoules() < dampedStart * 0.2,
            "positive mechanical losses must dissipate stored energy");

    auto invalid = p;
    invalid.couplingDampingNsPerM = -1.0;
    require(!damped.prepare(invalid), "negative coupling damping must be rejected");
    std::cout << "Passive string/bridge energy tests passed.\n";
    return 0;
}
