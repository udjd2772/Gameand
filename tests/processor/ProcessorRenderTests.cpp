#include "PluginProcessor.h"

#include <algorithm>
#include <cmath>
#include <chrono>
#include <cstdlib>
#include <array>
#include <iostream>
#include <memory>

static_assert(GameandAudioProcessor::maximumPolyphony == 256,
    "the production processor polyphony must remain fixed at 256 voices");
static_assert(GameandAudioProcessor::polyphonyChoices
    == std::array<std::size_t, 1> {{ 256 }},
    "the only supported polyphony setting must be 256 voices");

namespace
{
void require(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\\n';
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
    constexpr int blockSize = 256;
    constexpr int blockCount = 188;
    constexpr int noteOnOffset = 32;
    constexpr int noteOffBlock = 140;
    constexpr int noteOffOffset = 96;

    auto processor = std::make_unique<GameandAudioProcessor>();
    require(processor->getPolyphony() == 256,
        "default polyphony must be fixed at 256 voices");
    processor->setPolyphony(32);
    require(processor->getPolyphony() == 256,
        "polyphony must not be lowered below the fixed 256-voice capacity");
    processor->setPolyphony(128);
    require(processor->getPolyphony() == 256,
        "polyphony must not be changed to 128 voices");
    processor->setPolyphony(384);
    require(processor->getPolyphony() == 256,
        "polyphony must not be raised above the fixed 256-voice capacity");
    processor->setPolyphony(256);
    require(processor->getPolyphony() == 256,
        "explicit 256-voice setting must remain 256");
    processor->setCourseBridgeVelocityCaptureEnabled(true);
    processor->prepareToPlay(sampleRate, blockSize);

    juce::AudioBuffer<float> buffer(2, blockSize);
    juce::MidiBuffer midi;
    double peak = 0.0;
    double squareSum = 0.0;
    std::size_t measuredSamples = 0;
    double maxAdjacentDelta = 0.0;
    float previousLeft = 0.0f;
    bool havePrevious = false;
    std::array<double, 24000> renderedSamples {};

    const auto renderStart = std::chrono::steady_clock::now();
    for (int block = 0; block < blockCount; ++block)
    {
        buffer.clear();
        midi.clear();
        if (block == 0)
            midi.addEvent(juce::MidiMessage::noteOn(1, 69, static_cast<juce::uint8>(102)),
                          noteOnOffset);
        if (block == noteOffBlock)
            midi.addEvent(juce::MidiMessage::noteOff(1, 69), noteOffOffset);

        processor->processBlock(buffer, midi);
        require(midi.isEmpty(), "processor must consume the supplied MIDI events");

        for (int sample = 0; sample < blockSize; ++sample)
        {
            const auto left = buffer.getSample(0, sample);
            const auto right = buffer.getSample(1, sample);
            require(std::isfinite(left) && std::isfinite(right),
                    "actual processBlock output must remain finite");
            require(left == right,
                    "current mono radiation output must be identical on both channels");

            const auto absolute = std::abs(static_cast<double>(left));
            peak = std::max(peak, absolute);
            const auto absoluteSample = static_cast<std::size_t>(block * blockSize + sample);
            if (absoluteSample < renderedSamples.size())
                renderedSamples[absoluteSample] = static_cast<double>(left);
            if (block > 0 || sample >= noteOnOffset)
            {
                squareSum += static_cast<double>(left) * static_cast<double>(left);
                ++measuredSamples;
            }

            if (havePrevious)
                maxAdjacentDelta = std::max(maxAdjacentDelta,
                    std::abs(static_cast<double>(left) - previousLeft));
            previousLeft = left;
            havePrevious = true;

            if (block == 0 && sample < noteOnOffset)
                require(left == 0.0f && right == 0.0f,
                        "audio before the scheduled MIDI note-on must be silent");
        }
    }

    const auto renderEnd = std::chrono::steady_clock::now();
    const auto renderMilliseconds = std::chrono::duration<double, std::milli>(
        renderEnd - renderStart).count();
    const auto rms = measuredSamples > 0
        ? std::sqrt(squareSum / static_cast<double>(measuredSamples)) : 0.0;
    const auto expectedLag = static_cast<std::size_t>(std::llround(sampleRate / 440.0));
    double bestOutputCorrelation = -1.0;
    std::size_t bestOutputLag = expectedLag;
    for (std::size_t lag = expectedLag - 3; lag <= expectedLag + 3; ++lag)
    {
        const auto value = normalizedCorrelation(renderedSamples, 7200, 12000, lag);
        if (value > bestOutputCorrelation)
        {
            bestOutputCorrelation = value;
            bestOutputLag = lag;
        }
    }
    const auto outputBefore = normalizedCorrelation(
        renderedSamples, 7200, 12000, bestOutputLag - 1);
    const auto outputAfter = normalizedCorrelation(
        renderedSamples, 7200, 12000, bestOutputLag + 1);
    const auto outputCurvature = outputBefore - 2.0 * bestOutputCorrelation
                               + outputAfter;
    const auto outputFractionalLag = std::abs(outputCurvature) > 1.0e-12
        ? 0.5 * (outputBefore - outputAfter) / outputCurvature : 0.0;
    const auto outputRefinedLag = static_cast<double>(bestOutputLag)
        + std::clamp(outputFractionalLag, -0.5, 0.5);
    const auto outputDominantPeriodicityHz = sampleRate / outputRefinedLag;

    require(processor->courseBridgeVelocityCaptureSampleCount() >= renderedSamples.size(),
        "source-side A4 bridge-velocity capture must contain the full pitch-analysis window");
    std::array<double, 24000> courseBridgeVelocitySamples {};
    for (std::size_t i = 0; i < courseBridgeVelocitySamples.size(); ++i)
        courseBridgeVelocitySamples[i] =
            processor->courseBridgeVelocityCaptureSample(i);

    double bestCourseCorrelation = -1.0;
    std::size_t bestCourseLag = expectedLag;
    for (std::size_t lag = expectedLag - 3; lag <= expectedLag + 3; ++lag)
    {
        const auto value = normalizedCorrelation(
            courseBridgeVelocitySamples, 7200, 12000, lag);
        if (value > bestCourseCorrelation)
        {
            bestCourseCorrelation = value;
            bestCourseLag = lag;
        }
    }
    const auto courseBefore = normalizedCorrelation(
        courseBridgeVelocitySamples, 7200, 12000, bestCourseLag - 1);
    const auto courseAfter = normalizedCorrelation(
        courseBridgeVelocitySamples, 7200, 12000, bestCourseLag + 1);
    const auto courseCurvature = courseBefore - 2.0 * bestCourseCorrelation
                               + courseAfter;
    const auto courseFractionalLag = std::abs(courseCurvature) > 1.0e-12
        ? 0.5 * (courseBefore - courseAfter) / courseCurvature : 0.0;
    const auto courseRefinedLag = static_cast<double>(bestCourseLag)
        + std::clamp(courseFractionalLag, -0.5, 0.5);
    const auto estimatedCourseBridgePitchHz = sampleRate / courseRefinedLag;

    std::cout << "ACTUAL JUCE processBlock MIDI render (FAILED pending final acceptance): "
              << "peak=" << peak << ", RMS=" << rms
              << ", max-adjacent-delta=" << maxAdjacentDelta
              << ", sample-rate=" << sampleRate
              << ", note-on-offset=" << noteOnOffset
              << ", note-off=" << noteOffBlock * blockSize + noteOffOffset
              << " samples, render-time-ms=" << renderMilliseconds
              << ", realtime-factor=" << renderMilliseconds / 1000.0
              << ", estimated-course-bridge-A4-Hz=" << estimatedCourseBridgePitchHz
              << ", course-bridge-periodicity=" << bestCourseCorrelation
              << ", radiated-pressure-dominant-periodicity-Hz=" << outputDominantPeriodicityHz
              << ", pressure-periodicity=" << bestOutputCorrelation << "\\n";

    require(peak > 20.0e-6,
            "actual MIDI processor output must exceed the 20 uPa diagnostic floor");
    require(rms > 0.0, "actual MIDI processor output RMS must be non-zero");
    require(bestOutputCorrelation > 0.10,
            "actual processor soundboard output must retain measurable A4 periodicity");
    require(bestCourseCorrelation > 0.10,
            "A4 course bridge velocity must retain a measurable source periodicity");
    require(std::abs(estimatedCourseBridgePitchHz - 440.0) / 440.0 < 0.01,
            "A4 source-side course bridge pitch must remain within 1 percent of 440 Hz");
    require(processor->lastBridgePortSolveConverged(),
            "single-note production bridge-port solve must converge");
    require(processor->lastBridgePortSolveIterations() > 0
            && processor->lastBridgePortSolveIterations() <= 32
            && processor->lastBridgePortSolveResidualNewtons() <= 1.0e-8,
            "single-note production bridge-port residual must remain bounded");
    require(processor->lastBlockBridgePortSolveFailureSamples() == 0
            && processor->lastBlockMaximumBridgePortSolveIterations() <= 32,
            "single-note bridge-port solve must converge throughout the audio block sequence");
    require(processor->bridgePortWorkRelativeResidualSincePrepare() < 1.0e-8,
            "single-note course/board discrete port work must close throughout the render");

    processor->releaseResources();
    return 0;
}

// CI trigger: Windows build and fixed-polyphony/MIDI-audio integration validation.
