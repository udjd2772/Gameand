#include "CoupledPianoCourse.h"
#include "ModalPiano.h"
#include "PianoScale.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>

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
    using namespace gameand::physics;
    constexpr double sampleRate = 48000.0;
    constexpr double pi = 3.1415926535897932384626433832795;

    const auto* a4 = PianoScale::find(69);
    require(a4 != nullptr, "A4 scale entry must exist");

    constexpr double steelYoungsModulusPa = 2.0e11;
    const auto coreDiameter = a4->steelCoreDiameterMm * 0.001;
    const auto coreSecondMoment = pi * std::pow(coreDiameter, 4.0) / 64.0;
    const auto bendingStiffness = steelYoungsModulusPa * coreSecondMoment;
    const auto effectiveTension = PianoScale::tensionForFundamental(*a4, bendingStiffness);
    require(effectiveTension > 0.0, "A4 effective tension must be positive");

    CoupledPianoCourse::Parameters courseParameters;
    courseParameters.sampleRate = sampleRate;
    courseParameters.stringCount = static_cast<std::size_t>(a4->stringsPerNote);
    courseParameters.modeLimit = static_cast<std::size_t>(std::clamp(
        static_cast<int>(std::floor(8000.0 / a4->frequencyHz)), 2,
        static_cast<int>(CoupledPianoCourse::maximumModesPerString)));
    courseParameters.hammerMassKg = 0.008;
    courseParameters.hammerGapMetres = 0.002;
    courseParameters.feltStiffnessNPerM = 2.0e8;
    courseParameters.feltExponent = 2.5;
    courseParameters.bridgeMassKg = 0.12;
    courseParameters.bridgeAngularFrequency = 2.0 * pi * (125.0 + 1.35 * 69.0);
    courseParameters.bridgeLossPerSecond = 0.65;
    courseParameters.damperPositionFraction = 0.70;
    courseParameters.damperDampingNsPerM = 0.025;

    for (std::size_t i = 0; i < courseParameters.stringCount; ++i)
    {
        auto& string = courseParameters.strings[i];
        string.lengthMetres = a4->speakingLengthMm * 0.001;
        string.tensionNewtons = effectiveTension;
        string.linearDensityKgPerMetre = a4->linearDensityGramsPerMetre * 0.001;
        string.bendingStiffnessNm2 = bendingStiffness;
        string.sigma0PerSecond = 0.4;
        string.sigma1MetresSquaredPerSecond = 0.00002;
        string.strikePosition = a4->hammerDistanceMm / a4->speakingLengthMm;
        const auto centre = 0.5 * static_cast<double>(courseParameters.stringCount - 1);
        string.detuningRatio = 1.0 + (static_cast<double>(i) - centre) * 0.00035;
    }

    CoupledPianoCourse course;
    require(course.prepare(courseParameters), "active A4 coupled course must prepare");
    require(course.activeModes(0) >= 4, "A4 course must retain enough partials");
    course.strike(2.55);

    Soundboard soundboard;
    require(soundboard.prepare(sampleRate), "reduced-order soundboard must prepare");
    require(soundboard.activeModeCount() == Soundboard::modeCount,
            "soundboard must retain the configured modal bank");
    soundboard.reset();

    std::array<double, 24000> bridgeForceSamples {};
    double pressurePeak = 0.0;
    double pressureSquareSum = 0.0;
    double bridgeForcePeak = 0.0;
    double bridgeVelocityPeak = 0.0;
    double hammerForcePeak = 0.0;
    double energyPeak = 0.0;
    constexpr int renderSamples = 48000;

    for (int i = 0; i < renderSamples; ++i)
    {
        if (i == 18000)
            course.release();

        (void) course.renderOneSample();
        const auto bridgeForce = course.bridgeDriveForceNewtons();
        if (i < static_cast<int>(bridgeForceSamples.size()))
            bridgeForceSamples[static_cast<std::size_t>(i)] = bridgeForce;

        bridgeForcePeak = std::max(bridgeForcePeak, std::abs(bridgeForce));
        bridgeVelocityPeak = std::max(bridgeVelocityPeak,
            std::abs(course.bridgeVelocityMetresPerSecond()));
        hammerForcePeak = std::max(hammerForcePeak, course.hammerContactForceNewtons());
        energyPeak = std::max(energyPeak, course.storedEnergyJoules());

        const auto keyPosition = static_cast<double>(69 - PianoScale::firstMidiNote)
                               / static_cast<double>(PianoScale::lastMidiNote - PianoScale::firstMidiNote);
        soundboard.addBridgeForce(bridgeForce, keyPosition);
        const auto pressure = soundboard.render();
        require(std::isfinite(pressure), "soundboard output must remain finite");
        pressurePeak = std::max(pressurePeak, std::abs(pressure));
        pressureSquareSum += pressure * pressure;
    }

    const auto pressureRms = std::sqrt(pressureSquareSum / static_cast<double>(renderSamples));
    const auto expectedLag = static_cast<std::size_t>(std::llround(sampleRate / 440.0));
    double bestCorrelation = -1.0;
    std::size_t bestLag = expectedLag;
    for (std::size_t lag = expectedLag - 3; lag <= expectedLag + 3; ++lag)
    {
        const auto value = normalizedCorrelation(bridgeForceSamples, 3000, 10000, lag);
        if (value > bestCorrelation)
        {
            bestCorrelation = value;
            bestLag = lag;
        }
    }
    const auto estimatedPitch = sampleRate / static_cast<double>(bestLag);

    std::cout << "ACTIVE coupled-course -> bridge -> soundboard integration: "
              << "strings=" << courseParameters.stringCount
              << ", modes-per-string=" << course.activeModes(0)
              << ", internal-substeps=" << course.internalSubsteps()
              << ", bridge-force-peak=" << bridgeForcePeak
              << ", bridge-velocity-peak=" << bridgeVelocityPeak
              << ", hammer-force-peak=" << hammerForcePeak
              << ", stored-energy-peak=" << energyPeak
              << ", pressure-peak-Pa=" << pressurePeak
              << ", pressure-RMS-Pa=" << pressureRms
              << ", bridge-force-A4-Hz=" << estimatedPitch
              << ", periodicity=" << bestCorrelation << '\\n';

    require(bridgeForcePeak > 0.0 && bridgeVelocityPeak > 0.0 && hammerForcePeak > 0.0,
            "hammer, string course, and bridge must exchange nonzero mechanical energy");
    require(pressurePeak > 20.0e-6 && pressureRms > 2.0e-6,
            "active soundboard path must produce measurable nonzero far-field pressure");
    require(bestCorrelation > 0.5,
            "active A4 course bridge force must retain a measurable periodic fundamental");
    require(std::abs(estimatedPitch - 440.0) / 440.0 < 0.01,
            "active coupled-course A4 fundamental must remain within 1 percent of 440 Hz");
    return 0;
}
