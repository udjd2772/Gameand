#include "CoupledPianoCourse.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

int main()
{
    using gameand::physics::CoupledPianoCourse;
    CoupledPianoCourse::Parameters p;
    p.sampleRate = 48000.0;
    p.stringCount = 3;
    for (std::size_t i = 0; i < 3; ++i)
    {
        p.strings[i].lengthMetres = 0.3993;
        p.strings[i].tensionNewtons = 687.7;
        p.strings[i].linearDensityKgPerMetre = 0.0055;
        p.strings[i].bendingStiffnessNm2 = 0.00012;
        p.strings[i].detuningRatio = 1.0 + (static_cast<double>(i) - 1.0) * 0.00035;
    }
    CoupledPianoCourse course;
    if (!course.prepare(p) || course.activeModes(0) < 4 || course.internalSubsteps() < 1)
    {
        std::fprintf(stderr, "FAILED: prepare or mode allocation\n");
        return 1;
    }
    course.strike(2.0);
    const auto initial = course.storedEnergyJoules();
    double minEnergy = initial, maxEnergy = initial, peakForce = 0.0, peakBridge = 0.0;
    for (int i = 0; i < 24000; ++i)
    {
        course.renderOneSample();
        const auto e = course.storedEnergyJoules();
        if (!std::isfinite(e) || e < 0.0)
            return 2;
        minEnergy = std::min(minEnergy, e);
        maxEnergy = std::max(maxEnergy, e);
        peakForce = std::max(peakForce, course.hammerContactForceNewtons());
        peakBridge = std::max(peakBridge, std::abs(course.bridgeVelocityMetresPerSecond()));
    }
    const auto range = (maxEnergy - minEnergy) / std::max(initial, 1.0e-12);
    std::printf("Coupled course diagnostic (FAILED pending soundboard/radiation and piano validation): strings=3 modes=%zu/%zu/%zu substeps=%d initial-energy=%.9g range=%.9g peak-hammer-force=%.9g peak-bridge-velocity=%.9g\n",
        course.activeModes(0), course.activeModes(1), course.activeModes(2),
        course.internalSubsteps(), initial, range, peakForce, peakBridge);
    if (peakForce <= 0.0 || peakBridge <= 0.0 || range > 0.02)
    {
        std::fprintf(stderr, "FAILED: contact, bridge motion, or energy regression\n");
        return 3;
    }
    return 0;
}
