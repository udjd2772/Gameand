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
        std::cerr << "FAILED: " << message << '\n';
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
    constexpr int blockCount = 188; // just over one second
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
    // Radiated pressure is filtered by the coupled plate modes; its dominant
    // autocorrelation lag is retained as an output diagnostic, not treated as
    // a direct measurement of the string-source fundamental.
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
    std::cout << "SINGLE-NOTE DISCRETE PORT-WORK DIAGNOSTIC: max-absolute-residual="
              << processor->lastBlockBridgePortWorkResidualJoules()
              << " J, max-relative-residual="
              << processor->lastBlockBridgePortWorkRelativeResidual() << "\n";
    require(processor->bridgePortWorkRelativeResidualSincePrepare() < 1.0e-8,
            "single-note course/board discrete port work must close throughout the render");

    processor->releaseResources();

    // Exercise JUCE's negotiated double-precision host path.
    require(processor->supportsDoublePrecisionProcessing(),
        "processor must advertise its implemented float64 host path");
    constexpr std::array<double, 5> doubleSampleRates {{ 44100.0, 48000.0, 96000.0, 192000.0, 384000.0 }};
    for (const auto selectedRate : doubleSampleRates)
    {
        auto doubleProcessor = std::make_unique<GameandAudioProcessor>();
        doubleProcessor->prepareToPlay(selectedRate, blockSize);
        juce::AudioBuffer<double> doubleBuffer(2, blockSize);
        juce::MidiBuffer doubleMidi;
        double doublePeak = 0.0;
        for (int block = 0; block < 16; ++block)
        {
            doubleBuffer.clear(); doubleMidi.clear();
            if (block == 0) doubleMidi.addEvent(juce::MidiMessage::noteOn(1, 69, static_cast<juce::uint8>(102)), 0);
            doubleProcessor->processBlock(doubleBuffer, doubleMidi);
            require(doubleMidi.isEmpty(), "float64 processor must consume MIDI events");
            for (int sample = 0; sample < blockSize; ++sample)
            {
                const auto left = doubleBuffer.getSample(0, sample);
                const auto right = doubleBuffer.getSample(1, sample);
                require(std::isfinite(left) && std::isfinite(right), "float64 output must remain finite");
                require(left == right, "float64 mono radiation must remain coherent in stereo");
                doublePeak = std::max(doublePeak, std::abs(left));
            }
        }
        std::cout << "Selectable sample-rate float64 processor diagnostic: rate=" << selectedRate << ", peak=" << doublePeak << "\\n";
        require(doublePeak > 20.0e-6, "all selectable rates must produce non-silent float64 output");
        doubleProcessor->releaseResources();
    }
    // Sustain-pedal integration: with CC64 down, note-off must leave the
    // damper lifted; without the pedal the same note must decay faster.
    const auto measureLateReleaseRms = [&](bool pedalDown)
    {
        auto pedalProcessor = std::make_unique<GameandAudioProcessor>();
        pedalProcessor->prepareToPlay(sampleRate, blockSize);
        juce::AudioBuffer<float> pedalBuffer(2, blockSize);
        juce::MidiBuffer pedalMidi;
        double lateSquares = 0.0;
        std::size_t lateCount = 0;
        // Hold CC64 beyond the former five-second retirement deadline and
        // measure only the final 250 ms of the hold.
        constexpr int pedalReleaseBlock = 999;
        for (int block = 0; block <= pedalReleaseBlock; ++block)
        {
            pedalBuffer.clear();
            pedalMidi.clear();
            if (block == 0)
                pedalMidi.addEvent(juce::MidiMessage::noteOn(
                    1, 69, static_cast<juce::uint8>(102)), 0);
            if (pedalDown && block == 1)
                pedalMidi.addEvent(juce::MidiMessage::controllerEvent(1, 64, 127), 0);
            if (block == 2)
                pedalMidi.addEvent(juce::MidiMessage::noteOff(1, 69), 0);
            if (pedalDown && block == pedalReleaseBlock)
                pedalMidi.addEvent(juce::MidiMessage::controllerEvent(1, 64, 0), 0);
            pedalProcessor->processBlock(pedalBuffer, pedalMidi);
            require(pedalMidi.isEmpty(), "processor must consume sustain-pedal MIDI events");
            if (block >= 950 && block < pedalReleaseBlock)
                for (int sample = 0; sample < blockSize; ++sample)
                {
                    const auto value = static_cast<double>(pedalBuffer.getSample(0, sample));
                    require(std::isfinite(value), "sustain-pedal render must remain finite");
                    lateSquares += value * value;
                    ++lateCount;
                }
        }
        pedalProcessor->releaseResources();
        return std::sqrt(lateSquares / static_cast<double>(std::max<std::size_t>(1, lateCount)));
    };
    const auto ordinaryReleaseRms = measureLateReleaseRms(false);
    const auto sustainedReleaseRms = measureLateReleaseRms(true);
    std::cout << "SUSTAIN PEDAL release-envelope diagnostic: ordinary-RMS="
              << ordinaryReleaseRms << ", pedal-held-RMS=" << sustainedReleaseRms << "\\n";
    require(sustainedReleaseRms > ordinaryReleaseRms * 1.25,
        "MIDI CC64 sustain pedal must hold the damper clear and preserve note energy");

    // Explicitly exercise the top four keys through the production processor.
    // The per-key course cache must not silently reject notes whose retained
    // stiff-string partial count is smaller near Nyquist.
    for (int note = 105; note <= 108; ++note)
    {
        auto highNoteProcessor = std::make_unique<GameandAudioProcessor>();
        highNoteProcessor->prepareToPlay(sampleRate, blockSize);
        juce::AudioBuffer<float> highNoteBuffer(2, blockSize);
        juce::MidiBuffer highNoteMidi;
        highNoteMidi.addEvent(juce::MidiMessage::noteOn(
            1, note, static_cast<juce::uint8>(102)), 0);
        highNoteProcessor->processBlock(highNoteBuffer, highNoteMidi);
        double highNotePeak = 0.0;
        for (int sample = 0; sample < blockSize; ++sample)
        {
            const auto left = highNoteBuffer.getSample(0, sample);
            const auto right = highNoteBuffer.getSample(1, sample);
            require(std::isfinite(left) && std::isfinite(right),
                    "top-register processor output must remain finite");
            highNotePeak = std::max(highNotePeak,
                std::abs(static_cast<double>(left)));
        }
        std::cout << "TOP-REGISTER MIDI NOTE diagnostic: note=" << note
                  << ", peak=" << highNotePeak << "\n";
        require(highNotePeak > 20.0e-6,
                "top four piano keys must produce non-silent processor output");
        highNoteProcessor->releaseResources();
    }

    // Exercise every user-selectable production host rate through the real
    // float32 JUCE processor path. The host supplies the rate; the plugin does
    // not attempt to reconfigure a DAW's physical audio device.
    constexpr std::array<double, 5> selectableSampleRates {{
        44100.0, 48000.0, 96000.0, 192000.0, 384000.0
    }};
    for (const auto selectedRate : selectableSampleRates)
    {
        auto rateProcessor = std::make_unique<GameandAudioProcessor>();
        rateProcessor->prepareToPlay(selectedRate, blockSize);
        juce::AudioBuffer<float> rateBuffer(2, blockSize);
        juce::MidiBuffer rateMidi;
        double ratePeak = 0.0;
        const auto rateStart = std::chrono::steady_clock::now();
        for (int block = 0; block < 16; ++block)
        {
            rateBuffer.clear();
            rateMidi.clear();
            if (block == 0)
                rateMidi.addEvent(juce::MidiMessage::noteOn(
                    1, 69, static_cast<juce::uint8>(102)), 0);
            rateProcessor->processBlock(rateBuffer, rateMidi);
            require(rateMidi.isEmpty(),
                "selected-rate processor must consume MIDI events");
            for (int sample = 0; sample < blockSize; ++sample)
            {
                const auto left = rateBuffer.getSample(0, sample);
                const auto right = rateBuffer.getSample(1, sample);
                require(std::isfinite(left) && std::isfinite(right),
                    "selected-rate float32 output must remain finite");
                require(left == right,
                    "selected-rate mono radiation must remain coherent in stereo");
                ratePeak = std::max(ratePeak,
                    std::abs(static_cast<double>(left)));
            }
        }
        const auto rateEnd = std::chrono::steady_clock::now();
        const auto rateMilliseconds = std::chrono::duration<double, std::milli>(
            rateEnd - rateStart).count();
        std::cout << "Selectable sample-rate float32 processor diagnostic: rate="
                  << selectedRate << ", peak=" << ratePeak
                  << ", render-time-ms=" << rateMilliseconds
                  << ", samples=" << 16 * blockSize << "\\n";
        require(ratePeak > 20.0e-6,
            "all selectable sample rates must produce non-silent processor output");
        rateProcessor->releaseResources();
    }

    // Six-note production render: functional and numerical checks only.
    auto chordProcessor = std::make_unique<GameandAudioProcessor>();
    chordProcessor->prepareToPlay(sampleRate, blockSize);
    double chordPeak = 0.0, chordSquareSum = 0.0;
    std::size_t chordSamples = 0;
    const std::array<int, 6> chordNotes {{48, 55, 60, 64, 67, 72}};
    for (int block = 0; block < blockCount; ++block)
    {
        buffer.clear();
        midi.clear();
        if (block == 0)
            for (std::size_t i = 0; i < chordNotes.size(); ++i)
                midi.addEvent(juce::MidiMessage::noteOn(1, chordNotes[i], static_cast<juce::uint8>(88)),
                              static_cast<int>(i * 8));
        if (block == noteOffBlock)
            for (const auto note : chordNotes)
                midi.addEvent(juce::MidiMessage::noteOff(1, note), noteOffOffset);
        chordProcessor->processBlock(buffer, midi);
        for (int sample = 0; sample < blockSize; ++sample)
        {
            const auto left = buffer.getSample(0, sample);
            const auto right = buffer.getSample(1, sample);
            require(std::isfinite(left) && std::isfinite(right), "six-note output must remain finite");
            require(std::abs(left) < 1.0f && std::abs(right) < 1.0f, "six-note output must not clip");
            chordPeak = std::max(chordPeak, std::abs(static_cast<double>(left)));
            chordSquareSum += static_cast<double>(left) * static_cast<double>(left);
            ++chordSamples;
        }
    }
    const auto chordRms = std::sqrt(chordSquareSum / static_cast<double>(chordSamples));
    std::cout << "SIX-NOTE JUCE processBlock functional diagnostic (timing omitted): peak=" << chordPeak
              << ", RMS=" << chordRms
              << ", mean-port-solve-iterations="
              << chordProcessor->bridgePortSolveMeanIterationsSincePrepare()
              << ", maximum-port-solve-iterations="
              << chordProcessor->bridgePortSolveMaximumIterationsSincePrepare()
              << ", solve-failure-samples="
              << chordProcessor->bridgePortSolveFailureSamplesSincePrepare()
              << ", maximum-port-work-relative-residual="
              << chordProcessor->bridgePortWorkRelativeResidualSincePrepare() << "\n";
    require(chordPeak > 20.0e-6 && chordRms > 0.0, "six-note output must be non-silent");
    require(chordProcessor->lastBridgePortSolveConverged()
            && chordProcessor->bridgePortSolveFailureSamplesSincePrepare() == 0,
        "six-note production bridge-port solve must converge throughout the render");
    require(chordProcessor->bridgePortWorkRelativeResidualSincePrepare() < 1.0e-8,
        "six-note course/board discrete port work must close throughout the render");
    chordProcessor->releaseResources();

    // Reuse the six-note processor object to avoid placing a third large
    // processor/voice bank on the test thread's limited Windows stack.
    // Twelve simultaneous notes are a functional polyphony integration check only.
    chordProcessor->prepareToPlay(sampleRate, blockSize);
    double twelvePeak = 0.0, twelveSquareSum = 0.0;
    std::size_t twelveSamples = 0;
    const std::array<int, 12> twelveNotes {{
        36, 40, 43, 48, 52, 55, 60, 64, 67, 72, 76, 79
    }};
    for (int block = 0; block < blockCount; ++block)
    {
        buffer.clear();
        midi.clear();
        if (block == 0)
            for (std::size_t i = 0; i < twelveNotes.size(); ++i)
                midi.addEvent(juce::MidiMessage::noteOn(1, twelveNotes[i],
                    static_cast<juce::uint8>(88)), static_cast<int>(i * 4));
        if (block == noteOffBlock)
            for (const auto note : twelveNotes)
                midi.addEvent(juce::MidiMessage::noteOff(1, note), noteOffOffset);
        chordProcessor->processBlock(buffer, midi);
        require(midi.isEmpty(), "processor must consume twelve-note MIDI events");
        for (int sample = 0; sample < blockSize; ++sample)
        {
            const auto left = buffer.getSample(0, sample);
            const auto right = buffer.getSample(1, sample);
            require(std::isfinite(left) && std::isfinite(right),
                "twelve-note output must remain finite");
            require(std::abs(left) < 1.0f && std::abs(right) < 1.0f,
                "twelve-note output must not clip");
            twelvePeak = std::max(twelvePeak, std::abs(static_cast<double>(left)));
            twelveSquareSum += static_cast<double>(left) * static_cast<double>(left);
            ++twelveSamples;
        }
    }
    const auto twelveRms = std::sqrt(twelveSquareSum / static_cast<double>(twelveSamples));
    std::cout << "TWELVE-NOTE JUCE processBlock functional diagnostic (no timing gate): peak="
              << twelvePeak << ", RMS=" << twelveRms << "\\n";
    require(twelvePeak > 20.0e-6 && twelveRms > 0.0,
        "twelve-note output must be non-silent");
    // Twelve-note timing/RTF is intentionally not measured or used as a
    // pass/fail condition. This section checks only finite, non-clipping,
    // non-silent multi-note signal behavior.
    chordProcessor->releaseResources();

    // Sixteen-note production render: functional and numerical checks only.
    // Six-/sixteen-note timing is excluded from acceptance by user direction.
    chordProcessor->prepareToPlay(sampleRate, blockSize);
    double sixteenPeak = 0.0, sixteenSquareSum = 0.0;
    std::size_t sixteenSamples = 0;
    const std::array<int, 16> sixteenNotes {{
        36, 38, 40, 43, 45, 48, 50, 52,
        55, 57, 60, 62, 64, 67, 69, 72
    }};
    for (int block = 0; block < blockCount; ++block)
    {
        buffer.clear();
        midi.clear();
        if (block == 0)
            for (std::size_t i = 0; i < sixteenNotes.size(); ++i)
                midi.addEvent(juce::MidiMessage::noteOn(1, sixteenNotes[i],
                    static_cast<juce::uint8>(88)), static_cast<int>(i * 4));
        if (block == noteOffBlock)
            for (const auto note : sixteenNotes)
                midi.addEvent(juce::MidiMessage::noteOff(1, note), noteOffOffset);
        chordProcessor->processBlock(buffer, midi);
        require(midi.isEmpty(), "processor must consume sixteen-note MIDI events");
        for (int sample = 0; sample < blockSize; ++sample)
        {
            const auto left = buffer.getSample(0, sample);
            const auto right = buffer.getSample(1, sample);
            require(std::isfinite(left) && std::isfinite(right),
                "sixteen-note output must remain finite");
            require(std::abs(left) < 1.0f && std::abs(right) < 1.0f,
                "sixteen-note output must not clip");
            sixteenPeak = std::max(sixteenPeak, std::abs(static_cast<double>(left)));
            sixteenSquareSum += static_cast<double>(left) * static_cast<double>(left);
            ++sixteenSamples;
        }
    }
    const auto sixteenRms = std::sqrt(sixteenSquareSum
        / static_cast<double>(sixteenSamples));
    std::cout << "SIXTEEN-NOTE JUCE processBlock functional diagnostic (timing omitted): peak="
              << sixteenPeak << ", RMS=" << sixteenRms << "\\n";
    require(sixteenPeak > 20.0e-6 && sixteenRms > 0.0,
        "sixteen-note output must be non-silent");
    require(chordProcessor->lastBridgePortSolveConverged(),
        "sixteen-note production bridge-port solve must converge");
    require(chordProcessor->lastBridgePortSolveIterations() > 0
            && chordProcessor->lastBridgePortSolveIterations() <= 32
            && chordProcessor->lastBridgePortSolveResidualNewtons() <= 1.0e-8,
        "sixteen-note production bridge-port residual must remain bounded");
    require(chordProcessor->lastBlockBridgePortSolveFailureSamples() == 0
            && chordProcessor->lastBlockMaximumBridgePortSolveIterations() <= 32,
        "sixteen-note bridge-port solve must converge throughout the audio block sequence");
    std::cout << "SIXTEEN-NOTE DISCRETE PORT-WORK DIAGNOSTIC: max-absolute-residual="
              << chordProcessor->lastBlockBridgePortWorkResidualJoules()
              << " J, max-relative-residual="
              << chordProcessor->lastBlockBridgePortWorkRelativeResidual() << "\n";
    require(chordProcessor->lastBlockBridgePortWorkRelativeResidual() < 1.0e-8,
        "sixteen-note course/board discrete port work must close within tolerance");
    chordProcessor->releaseResources();

    // Send 257 same-time Note On events into the real processor, then let
    // processBlock render one sample with all 256 slots active. The 257th
    // assignment must steal the oldest voice without changing the fixed cap.
    auto polyphonyProbe = std::make_unique<GameandAudioProcessor>();
    polyphonyProbe->prepareToPlay(sampleRate, 1);
    juce::AudioBuffer<float> polyphonyBuffer(2, 1);
    juce::MidiBuffer polyphonyMidi;
    for (std::size_t event = 0; event < 257; ++event)
        polyphonyMidi.addEvent(juce::MidiMessage::noteOn(
            1, 69, static_cast<juce::uint8>(80)), 0);

    polyphonyProbe->processBlock(polyphonyBuffer, polyphonyMidi);
    require(polyphonyMidi.isEmpty(),
        "processor must consume all 257 simultaneous MIDI Note On events");
    require(polyphonyProbe->activeVoiceCountForDiagnostics() == 256,
        "257 incoming notes must occupy exactly 256 active voice slots with oldest-voice stealing");
    require(polyphonyProbe->lastBridgePortSolveConverged()
            && polyphonyProbe->lastBlockBridgePortSolveFailureSamples() == 0,
        "the audio engine must render a sample with all 256 voices active and converge its shared board-port solve");
    require(std::isfinite(polyphonyBuffer.getSample(0, 0))
            && std::isfinite(polyphonyBuffer.getSample(1, 0)),
        "one-sample 256-voice audio output must remain finite");
    polyphonyProbe->releaseResources();

    // Sustained functional integration: keep all 256 voices active across
    // consecutive multi-sample processBlock calls. This is deliberately not
    // a real-time-factor or performance gate.
    auto sustainedPolyphonyProbe = std::make_unique<GameandAudioProcessor>();
    constexpr int sustainedBlockSize = 64;
    constexpr int sustainedBlockCount = 64;
    sustainedPolyphonyProbe->prepareToPlay(sampleRate, sustainedBlockSize);
    juce::AudioBuffer<float> sustainedBuffer(2, sustainedBlockSize);
    juce::MidiBuffer sustainedMidi;
    for (std::size_t event = 0; event < 256; ++event)
        sustainedMidi.addEvent(juce::MidiMessage::noteOn(
            1, 69, static_cast<juce::uint8>(80)), 0);

    double sustainedPolyphonyPeak = 0.0;
    double sustainedPolyphonySquareSum = 0.0;
    std::size_t sustainedPolyphonySamples = 0;
    for (int block = 0; block < sustainedBlockCount; ++block)
    {
        sustainedBuffer.clear();
        if (block == 0)
        {
            sustainedPolyphonyProbe->processBlock(sustainedBuffer, sustainedMidi);
            require(sustainedMidi.isEmpty(),
                "processor must consume all 256 simultaneous MIDI Note On events");
        }
        else
        {
            sustainedPolyphonyProbe->processBlock(sustainedBuffer, sustainedMidi);
        }

        require(sustainedPolyphonyProbe->activeVoiceCountForDiagnostics() == 256,
            "all 256 voices must remain active throughout consecutive audio blocks");
        if (!sustainedPolyphonyProbe->lastBridgePortSolveConverged()
            || sustainedPolyphonyProbe->lastBlockBridgePortSolveFailureSamples() != 0)
        {
            std::cerr << "SUSTAINED 256-VOICE SOLVE FAILURE: block=" << block
                      << ", active-voices="
                      << sustainedPolyphonyProbe->activeVoiceCountForDiagnostics()
                      << ", failed-samples="
                      << sustainedPolyphonyProbe->lastBlockBridgePortSolveFailureSamples()
                      << ", final-iterations="
                      << sustainedPolyphonyProbe->lastBridgePortSolveIterations()
                      << ", final-residual-N="
                      << sustainedPolyphonyProbe->lastBridgePortSolveResidualNewtons()
                      << ", maximum-iterations-in-block="
                      << sustainedPolyphonyProbe->lastBlockMaximumBridgePortSolveIterations()
                      << ", cumulative-failed-samples="
                      << sustainedPolyphonyProbe->bridgePortSolveFailureSamplesSincePrepare()
                      << "\\n";
        }
        require(sustainedPolyphonyProbe->lastBridgePortSolveConverged()
                && sustainedPolyphonyProbe->lastBlockBridgePortSolveFailureSamples() == 0,
            "shared soundboard port solve must converge throughout sustained 256-voice rendering");
        require(sustainedPolyphonyProbe->lastBlockBridgePortWorkRelativeResidual() < 1.0e-8,
            "sustained 256-voice course/board discrete port work must remain within its existing tolerance");

        for (int sample = 0; sample < sustainedBlockSize; ++sample)
        {
            const auto left = sustainedBuffer.getSample(0, sample);
            const auto right = sustainedBuffer.getSample(1, sample);
            require(std::isfinite(left) && std::isfinite(right),
                "sustained 256-voice stereo output must remain finite");
            require(std::abs(left) < 1.0f && std::abs(right) < 1.0f,
                "sustained 256-voice stereo output must not clip");
            sustainedPolyphonyPeak = std::max(sustainedPolyphonyPeak,
                std::abs(static_cast<double>(left)));
            sustainedPolyphonySquareSum += static_cast<double>(left) * left;
            ++sustainedPolyphonySamples;
        }
    }
    const auto sustainedPolyphonyRms = std::sqrt(
        sustainedPolyphonySquareSum / static_cast<double>(sustainedPolyphonySamples));
    std::cout << "SUSTAINED 256-VOICE JUCE processBlock functional diagnostic (timing omitted): blocks="
              << sustainedBlockCount << ", samples="
              << sustainedPolyphonySamples << ", peak=" << sustainedPolyphonyPeak
              << ", RMS=" << sustainedPolyphonyRms << "\\n";
    require(sustainedPolyphonyPeak > 20.0e-6 && sustainedPolyphonyRms > 0.0,
        "sustained 256-voice processor output must be non-silent");
    sustainedPolyphonyProbe->releaseResources();

    return 0;
}

// CI trigger: Windows build and functional processor/physics validation.
