#include "CoupledPianoCourse.h"
#include "ModalPiano.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <vector>

namespace
{
using Clock = std::chrono::steady_clock;
constexpr double sampleRate = 48000.0;
constexpr std::size_t sampleCount = 48000;

gameand::physics::CoupledPianoCourse::Parameters courseParameters()
{
    using Course = gameand::physics::CoupledPianoCourse;
    Course::Parameters p;
    p.sampleRate = sampleRate;
    p.stringCount = 3;
    p.hammerMassKg = 0.008;
    p.hammerGapMetres = 0.002;
    p.feltForceScaleNewtons = 2.0e8;
    p.feltCompressionScaleMetres = 1.0;
    p.feltExponent = 2.5;
    p.feltRelaxationSeconds = 0.00025;
    p.feltHysteresisRatio = 0.0;
    p.damperFallTimeSeconds = 0.015;
    p.damperLiftTimeSeconds = 0.005;
    p.bridgeMassKg = 0.12;
    p.bridgeAngularFrequency = 2.0 * 3.14159265358979323846 * 218.15;
    p.bridgeLossPerSecond = 0.65;
    p.bridgeContactStiffnessNPerM = 4.8e5;
    p.bridgeContactDampingNsPerM = 2.5;
    for (std::size_t i = 0; i < p.stringCount; ++i)
    {
        auto& s = p.strings[i];
        s.lengthMetres = 0.3993;
        s.tensionNewtons = 687.7;
        s.linearDensityKgPerMetre = 0.0055;
        s.bendingStiffnessNm2 = 0.00012;
        s.sigma0PerSecond = 0.45;
        s.sigma1MetresSquaredPerSecond = 1.2e-7;
        s.strikePosition = 0.13;
        s.hammerRadiusMetres = 0.011;
        s.detuningRatio = 1.0 + (static_cast<double>(i) - 1.0) * 0.00035;
        s.damperPosition = 0.14;
        s.damperWidthMetres = 0.02;
        s.damperStrength = 0.1;
    }
    return p;
}

void require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(1);
    }
}

void runVoiceCount(std::size_t voiceCount)
{
    using Course = gameand::physics::CoupledPianoCourse;
    std::vector<Course> courses(voiceCount);
    const auto parameters = courseParameters();
    int minimumSubsteps = 1000000;
    int maximumSubsteps = 0;
    std::size_t minimumModesPerString = Course::maximumModesPerString;
    std::size_t maximumModesPerString = 0;
    for (auto& course : courses)
    {
        require(course.prepare(parameters), "course benchmark setup must prepare");
        course.strike(2.0);
        minimumSubsteps = std::min(minimumSubsteps, course.internalSubsteps());
        maximumSubsteps = std::max(maximumSubsteps, course.internalSubsteps());
        for (std::size_t stringIndex = 0; stringIndex < parameters.stringCount; ++stringIndex)
        {
            const auto modes = course.activeModes(stringIndex);
            minimumModesPerString = std::min(minimumModesPerString, modes);
            maximumModesPerString = std::max(maximumModesPerString, modes);
        }
    }

    // Store the exact course force traces so the soundboard can be timed
    // independently with realistic nonzero bridge-drive activity.
    std::vector<double> forceHistory(voiceCount * sampleCount, 0.0);
    const auto courseStart = Clock::now();
    for (std::size_t sample = 0; sample < sampleCount; ++sample)
    {
        for (std::size_t voice = 0; voice < voiceCount; ++voice)
        {
            courses[voice].setExternalBoardPortState(0.0, 0.0);
            (void) courses[voice].renderOneSample();
            forceHistory[voice * sampleCount + sample] =
                courses[voice].bridgeContactForceNewtons();
        }
    }
    const auto courseEnd = Clock::now();

    gameand::physics::Soundboard board;
    require(board.prepare(sampleRate), "soundboard benchmark setup must prepare");
    require(board.activeModeCount() == gameand::physics::Soundboard::modeCount,
        "benchmark must retain the complete configured coupled-plate mode set");
    const auto boardStart = Clock::now();
    double pressureAccumulator = 0.0;
    for (std::size_t sample = 0; sample < sampleCount; ++sample)
    {
        for (std::size_t voice = 0; voice < voiceCount; ++voice)
        {
            const auto keyPosition = static_cast<double>((voice * 7U) % 88U) / 87.0;
            board.addBridgeForce(forceHistory[voice * sampleCount + sample], keyPosition);
            (void) board.bridgeDisplacementAt(keyPosition);
            (void) board.bridgeVelocityAt(keyPosition);
        }
        pressureAccumulator += board.render();
    }
    const auto boardEnd = Clock::now();

    const auto courseMs = std::chrono::duration<double, std::milli>(
        courseEnd - courseStart).count();
    const auto boardMs = std::chrono::duration<double, std::milli>(
        boardEnd - boardStart).count();
    require(std::isfinite(pressureAccumulator),
        "isolated soundboard benchmark output must remain finite");

    std::cout << "PHYSICS COMPONENT PROFILE: voices=" << voiceCount
              << ", sample-rate=" << sampleRate
              << ", samples=" << sampleCount
              << ", course-ms=" << courseMs
              << ", board-ms=" << boardMs
              << ", isolated-sum-ms=" << (courseMs + boardMs)
              << ", course-us-per-voice-sample="
              << (courseMs * 1000.0 / (static_cast<double>(voiceCount) * sampleCount))
              << ", board-us-per-output-sample="
              << (boardMs * 1000.0 / static_cast<double>(sampleCount))
              << ", board-modes=" << board.activeModeCount()
              << ", course-substeps-range=" << minimumSubsteps << '-' << maximumSubsteps
              << ", string-modes-range=" << minimumModesPerString << '-' << maximumModesPerString
              << ", pressure-check=" << pressureAccumulator << '\n';
}

double runBridgePortProjectionTrial(std::size_t requestedPortCount,
                                     double& outputAccumulator)
{
    gameand::physics::Soundboard board;
    require(board.prepare(sampleRate), "soundboard projection benchmark setup must prepare");
    require(board.activeModeCount() == gameand::physics::Soundboard::modeCount,
        "projection benchmark must retain the complete configured coupled-plate mode set");

    constexpr std::size_t voices = 6;
    constexpr std::size_t warmupSamples = 4096;
    std::array<double, voices> keyPositions {};
    for (std::size_t voice = 0; voice < voices; ++voice)
        keyPositions[voice] = static_cast<double>((voice * 7U) % 88U) / 87.0;

    const auto renderSample = [&](bool accumulate) noexcept
    {
        double sampleOutput = 0.0;
        for (std::size_t voice = 0; voice < voices; ++voice)
            board.addBridgeForce(0.01 * static_cast<double>(voice + 1U), keyPositions[voice]);

        for (std::size_t port = 0; port < requestedPortCount; ++port)
        {
            const auto zone = requestedPortCount == 1
                ? std::size_t { 3 }
                : (port * gameand::physics::Soundboard::bridgeZoneCount) / requestedPortCount;
            const auto position = (static_cast<double>(zone) + 0.5)
                                / static_cast<double>(gameand::physics::Soundboard::bridgeZoneCount);
            sampleOutput += board.bridgeDisplacementAt(position);
            sampleOutput += board.bridgeVelocityAt(position);
        }
        sampleOutput += board.render();
        if (accumulate)
            outputAccumulator += sampleOutput;
    };

    // Warm the code/data path and modal recurrence before starting the clock.
    // This avoids making the first zone-count case systematically pay cold-start cost.
    for (std::size_t sample = 0; sample < warmupSamples; ++sample)
        renderSample(false);

    outputAccumulator = 0.0;
    const auto begin = Clock::now();
    for (std::size_t sample = 0; sample < sampleCount; ++sample)
        renderSample(true);
    const auto finish = Clock::now();

    require(std::isfinite(outputAccumulator),
        "bridge-port projection benchmark output must remain finite");
    return std::chrono::duration<double, std::milli>(finish - begin).count();
}

void runBridgePortProjectionProfiles()
{
    constexpr std::array<std::size_t, 4> zoneCounts { 0, 1, 4, 8 };
    constexpr std::size_t trialCount = 3;
    std::array<std::array<double, trialCount>, zoneCounts.size()> elapsed {};
    std::array<double, zoneCounts.size()> outputChecks {};

    // Rotate execution order between rounds to reduce systematic thermal,
    // frequency-scaling, and first-case bias. Report the median and full range.
    constexpr std::array<std::array<std::size_t, zoneCounts.size()>, trialCount> order {{
        {{ 0, 1, 2, 3 }},
        {{ 3, 2, 1, 0 }},
        {{ 1, 3, 0, 2 }}
    }};

    for (std::size_t trial = 0; trial < trialCount; ++trial)
    {
        for (const auto zoneIndex : order[trial])
            elapsed[zoneIndex][trial] =
                runBridgePortProjectionTrial(zoneCounts[zoneIndex], outputChecks[zoneIndex]);
    }

    for (std::size_t zoneIndex = 0; zoneIndex < zoneCounts.size(); ++zoneIndex)
    {
        auto sorted = elapsed[zoneIndex];
        std::sort(sorted.begin(), sorted.end());
        const auto medianMs = sorted[trialCount / 2];
        std::cout << "SOUNDBOARD PORT PROJECTION PROFILE: requested-zones="
                  << zoneCounts[zoneIndex] << ", trials=" << trialCount
                  << ", median-ms=" << medianMs
                  << ", min-ms=" << sorted.front()
                  << ", max-ms=" << sorted.back()
                  << ", median-us-per-output-sample="
                  << (medianMs * 1000.0 / static_cast<double>(sampleCount))
                  << ", board-modes=" << gameand::physics::Soundboard::modeCount
                  << ", output-check=" << outputChecks[zoneIndex] << '\n';
    }
}

}

int main()
{
    runVoiceCount(1);
    runVoiceCount(6);
    runVoiceCount(16);
    runBridgePortProjectionProfiles();
    return 0;
}
