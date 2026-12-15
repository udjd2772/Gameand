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
        std::cerr << "FAIL: " << message << '\\n';
        std::exit(1);
    }
}
}

int main()
{
    PassiveStringBridge::Parameters p;
    p.sampleRate = 48000.0;
    p.modalMassKg = 0.12;
    p.angularFrequency = 2.0 * 3.14159265358979323846 * 220.0;
    p.couplingStiffnessNPerM = 1200.0;
    p.couplingDampingNsPerM = 0.35;
    p.lossPerSecond = 0.65;

    PassiveStringBridge bridge;
    require(bridge.prepare(p), "bridge mode must prepare with finite passive parameters");

    double peakReaction = 0.0;
    double peakBridgeVelocity = 0.0;
    for (int i = 0; i < 48000; ++i)
    {
        // A deterministic string-pickup displacement/velocity test signal.
        const auto phase = 2.0 * 3.14159265358979323846 * 220.0
                         * static_cast<double>(i) / p.sampleRate;
        const auto displacement = 0.0001 * std::sin(phase);
        const auto velocity = 0.0001 * 2.0 * 3.14159265358979323846 * 220.0
                            * std::cos(phase);
        const auto reaction = bridge.reactionForce(displacement, velocity);
        require(std::isfinite(reaction), "bridge reaction force must remain finite");
        require(std::isfinite(bridge.bridgeVelocityMetresPerSecond()),
                "bridge modal velocity must remain finite");
        require(std::isfinite(bridge.storedBridgeEnergyJoules())
                && bridge.storedBridgeEnergyJoules() >= 0.0,
                "bridge stored energy must remain finite and non-negative");
        peakReaction = std::max(peakReaction, std::abs(reaction));
        peakBridgeVelocity = std::max(peakBridgeVelocity,
            std::abs(bridge.bridgeVelocityMetresPerSecond()));
    }
    require(peakReaction > 0.0, "string motion must create a reaction force");
    require(peakBridgeVelocity > 0.0, "string motion must excite the bridge mode");

    auto invalid = p;
    invalid.couplingDampingNsPerM = -1.0;
    require(!bridge.prepare(invalid), "negative coupling damping must be rejected");
    std::cout << "Bidirectional string/bridge interface tests passed. reaction peak="
              << peakReaction << ", bridge velocity peak=" << peakBridgeVelocity << '\\n';
    return 0;
}
