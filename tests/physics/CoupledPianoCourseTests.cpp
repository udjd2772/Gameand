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
    // This regression is deliberately lossless: energy drift must not be
    // confused with the physically expected decay caused by damping.
    p.bridgeLossPerSecond = 0.0;
    for (std::size_t i = 0; i < 3; ++i)
    {
        p.strings[i].lengthMetres = 0.3993;
        p.strings[i].tensionNewtons = 687.7;
        p.strings[i].linearDensityKgPerMetre = 0.0055;
        p.strings[i].bendingStiffnessNm2 = 0.00012;
        p.strings[i].sigma0PerSecond = 0.0;
        p.strings[i].sigma1MetresSquaredPerSecond = 0.0;
        p.strings[i].detuningRatio = 1.0 + (static_cast<double>(i) - 1.0) * 0.00035;
    }

    // Reject invalid integration-refinement settings rather than silently
    // falling back to a different numerical scheme.
    auto invalidOversampling = p;
    invalidOversampling.integrationOversampling = 17;
    CoupledPianoCourse invalidOversamplingModel;
    if (invalidOversamplingModel.prepare(invalidOversampling))
    {
        std::fprintf(stderr, "FAILED: out-of-range integration oversampling was accepted\n");
        return 12;
    }

    auto invalidModeLimit = p;
    invalidModeLimit.modeLimit = CoupledPianoCourse::maximumModesPerString + 1;
    CoupledPianoCourse invalidModeLimitModel;
    if (invalidModeLimitModel.prepare(invalidModeLimit))
    {
        std::fprintf(stderr, "FAILED: out-of-range modal budget was accepted\\n");
        return 17;
    }

    auto boundedModes = p;
    boundedModes.modeLimit = 12;
    CoupledPianoCourse boundedModeModel;
    if (!boundedModeModel.prepare(boundedModes) || boundedModeModel.activeModes(0) != 12)
    {
        std::fprintf(stderr, "FAILED: requested modal budget was not applied\\n");
        return 18;
    }

    // Exercise all valid piano-course cardinalities before the full unison case.
    for (std::size_t count = 1; count <= CoupledPianoCourse::maximumStrings; ++count)
    {
        auto topology = p;
        topology.stringCount = count;
        CoupledPianoCourse topologyModel;
        if (!topologyModel.prepare(topology) || topologyModel.activeModes(count - 1) < 4)
        {
            std::fprintf(stderr, "FAILED: valid course cardinality %zu was not prepared\n", count);
            return 9;
        }
        for (std::size_t unused = count; unused < CoupledPianoCourse::maximumStrings; ++unused)
            if (topologyModel.activeModes(unused) != 0)
                return 10;
    }

    CoupledPianoCourse course;
    if (!course.prepare(p) || course.activeModes(0) < 4 || course.internalSubsteps() < 1)
    {
        std::fprintf(stderr, "FAILED: prepare or mode allocation\n");
        return 1;
    }
    for (int factor = 2; factor <= 4; factor *= 2)
    {
        auto refined = p;
        refined.integrationOversampling = factor;
        CoupledPianoCourse refinedModel;
        if (!refinedModel.prepare(refined)
            || refinedModel.internalSubsteps() != course.internalSubsteps() * factor)
        {
            std::fprintf(stderr, "FAILED: internal substep count did not scale by %d\n", factor);
            return 13;
        }
    }

    // Verify the implementation's modal frequencies against the independent
    // stiff-string dispersion relation for every unison string and first modes.
    for (std::size_t s = 0; s < 3; ++s)
        for (std::size_t n = 1; n <= 8; ++n)
        {
            const auto& sp = p.strings[s];
            const auto k = static_cast<double>(n) * 3.14159265358979323846 / sp.lengthMetres;
            const auto expected = std::sqrt((sp.tensionNewtons / sp.linearDensityKgPerMetre) * k * k
                + (sp.bendingStiffnessNm2 / sp.linearDensityKgPerMetre) * k * k * k * k)
                * sp.detuningRatio / (2.0 * 3.14159265358979323846);
            const auto actual = course.modalFrequencyHz(s, n - 1);
            if (std::abs(actual - expected) > expected * 1.0e-12)
            {
                std::fprintf(stderr, "FAILED: modal frequency mismatch string=%zu mode=%zu expected=%.12g actual=%.12g\n", s, n, expected, actual);
                return 7;
            }
        }
    if (course.modalFrequencyHz(3, 0) != 0.0 || course.modalFrequencyHz(0, 99) != 0.0)
        return 8;

    // Compare the same physical initial-value problem at 1x, 2x and 4x
    // internal integration rates. The 4x trajectory is the numerical
    // reference; refinement must reduce the complete bridge-velocity error.
    constexpr std::size_t convergenceSamples = 2400;
    const auto renderTrajectory = [&](int oversampling)
    {
        auto parameters = p;
        parameters.integrationOversampling = oversampling;
        CoupledPianoCourse model;
        if (!model.prepare(parameters))
            return std::array<double, convergenceSamples> {};
        model.strike(2.0);
        std::array<double, convergenceSamples> trajectory {};
        for (std::size_t i = 0; i < convergenceSamples; ++i)
            trajectory[i] = model.renderOneSample();
        return trajectory;
    };
    const auto trajectory1x = renderTrajectory(1);
    const auto trajectory2x = renderTrajectory(2);
    const auto trajectory4x = renderTrajectory(4);
    double error1x = 0.0, error2x = 0.0, referenceNorm = 0.0;
    for (std::size_t i = 0; i < convergenceSamples; ++i)
    {
        const auto d1 = trajectory1x[i] - trajectory4x[i];
        const auto d2 = trajectory2x[i] - trajectory4x[i];
        error1x += d1 * d1;
        error2x += d2 * d2;
        referenceNorm += trajectory4x[i] * trajectory4x[i];
    }
    error1x = std::sqrt(error1x / std::max(referenceNorm, 1.0e-24));
    error2x = std::sqrt(error2x / std::max(referenceNorm, 1.0e-24));
    std::printf("Coupled-course temporal convergence (mechanics only): relative-error-1x=%.9g relative-error-2x=%.9g\n",
        error1x, error2x);
    if (!std::isfinite(error1x) || !std::isfinite(error2x)
        || error1x <= 1.0e-10 || error2x >= error1x * 0.8)
    {
        std::fprintf(stderr, "FAILED: refining the coupled-course time step did not converge\\n");
        return 11;
    }

    course.strike(2.0);
    const auto initial = course.storedEnergyJoules();
    double minEnergy = initial, maxEnergy = initial, peakForce = 0.0, peakBridge = 0.0;
    double peakBridgeDrive = 0.0;
    for (int i = 0; i < 24000; ++i)
    {
        course.renderOneSample();
        const auto e = course.storedEnergyJoules();
        if (!std::isfinite(e) || e < 0.0)
        {
            std::fprintf(stderr, "FAILED: non-finite or negative stored energy at sample %d\n", i);
            return 2;
        }
        minEnergy = std::min(minEnergy, e);
        maxEnergy = std::max(maxEnergy, e);
        peakForce = std::max(peakForce, course.hammerContactForceNewtons());
        peakBridge = std::max(peakBridge, std::abs(course.bridgeVelocityMetresPerSecond()));
        peakBridgeDrive = std::max(peakBridgeDrive, std::abs(course.bridgeDriveForceNewtons()));
    }
    const auto range = (maxEnergy - minEnergy) / std::max(initial, 1.0e-12);
    std::printf("Lossless coupled-course diagnostic (FAILED pending soundboard/radiation and piano validation): strings=3 modes=%zu/%zu/%zu substeps=%d initial-energy=%.9g range=%.9g peak-hammer-force=%.9g peak-bridge-velocity=%.9g peak-bridge-drive=%.9g\n",
        course.activeModes(0), course.activeModes(1), course.activeModes(2),
        course.internalSubsteps(), initial, range, peakForce, peakBridge, peakBridgeDrive);
    if (peakForce <= 0.0 || peakBridge <= 0.0 || peakBridgeDrive <= 0.0 || range > 0.02)
    {
        std::fprintf(stderr, "FAILED: contact, bridge motion, or lossless energy-convergence regression\n");
        return 3;
    }

    // A separate damped regression checks that positive losses remove energy;
    // it does not impose a lossless energy-range threshold on a damped system.
    p.bridgeLossPerSecond = 0.5;
    for (auto& string : p.strings)
        string.sigma0PerSecond = 0.2;
    CoupledPianoCourse damped;
    if (!damped.prepare(p))
    {
        std::fprintf(stderr, "FAILED: damped model prepare\n");
        return 4;
    }
    damped.strike(2.0);
    const auto dampedInitial = damped.storedEnergyJoules();
    for (int i = 0; i < 24000; ++i)
    {
        damped.renderOneSample();
        const auto e = damped.storedEnergyJoules();
        if (!std::isfinite(e) || e < 0.0 || e > dampedInitial * 1.02)
        {
            std::fprintf(stderr, "FAILED: damped energy became invalid or grew beyond tolerance at sample %d\n", i);
            return 5;
        }
    }
    const auto dampedFinal = damped.storedEnergyJoules();
    std::printf("Damped coupled-course diagnostic (FAILED pending physical calibration): initial-energy=%.9g final-energy=%.9g\n",
        dampedInitial, dampedFinal);
    if (dampedFinal >= dampedInitial)
    {
        std::fprintf(stderr, "FAILED: positive damping did not remove net energy\n");
        return 6;
    }

    // A key release must engage a point damper and remove energy even when
    // baseline string and bridge losses are zero.
    auto damperParameters = p;
    damperParameters.bridgeLossPerSecond = 0.0;
    damperParameters.damperDampingNsPerM = 0.5;
    for (auto& string : damperParameters.strings)
        string.sigma0PerSecond = 0.0;
    CoupledPianoCourse dampedByKeyRelease;
    if (!dampedByKeyRelease.prepare(damperParameters))
        return 14;
    dampedByKeyRelease.strike(2.0);
    for (int i = 0; i < 2400; ++i)
        dampedByKeyRelease.renderOneSample();
    const auto beforeRelease = dampedByKeyRelease.storedEnergyJoules();
    dampedByKeyRelease.release();
    for (int i = 0; i < 24000; ++i)
    {
        dampedByKeyRelease.renderOneSample();
        const auto energy = dampedByKeyRelease.storedEnergyJoules();
        if (!std::isfinite(energy) || energy < 0.0)
            return 15;
    }
    const auto afterRelease = dampedByKeyRelease.storedEnergyJoules();
    std::printf("Course damper release diagnostic (mechanics only): before=%.9g after=%.9g bridge-drive=%.9g\n",
        beforeRelease, afterRelease, dampedByKeyRelease.bridgeDriveForceNewtons());
    if (afterRelease >= beforeRelease * 0.5)
    {
        std::fprintf(stderr, "FAILED: key release damper did not sufficiently reduce course energy\n");
        return 16;
    }
    return 0;
}
