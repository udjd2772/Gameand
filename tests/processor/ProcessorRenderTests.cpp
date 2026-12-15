#include "PluginProcessor.h"

#include <algorithm>
#include <cmath>
#include <chrono>
#include <cstdlib>
#include <iostream>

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
    constexpr double sampleRate = 48000.0;
    constexpr int blockSize = 256;
    constexpr int blockCount = 188; // just over one second
    constexpr int noteOnOffset = 32;
    constexpr int noteOffBlock = 140;
    constexpr int noteOffOffset = 96;

    GameandAudioProcessor processor;
    processor.prepareToPlay(sampleRate, blockSize);

    juce::AudioBuffer<float> buffer(2, blockSize);
    juce::MidiBuffer midi;
    double peak = 0.0;
    double squareSum = 0.0;
    std::size_t measuredSamples = 0;
    double maxAdjacentDelta = 0.0;
    float previousLeft = 0.0f;
    bool havePrevious = false;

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

        processor.processBlock(buffer, midi);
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
    std::cout << "ACTUAL JUCE processBlock MIDI render (FAILED pending final acceptance): "
              << "peak=" << peak << ", RMS=" << rms
              << ", max-adjacent-delta=" << maxAdjacentDelta
              << ", sample-rate=" << sampleRate
              << ", note-on-offset=" << noteOnOffset
              << ", note-off=" << noteOffBlock * blockSize + noteOffOffset
              << " samples, render-time-ms=" << renderMilliseconds
              << ", realtime-factor=" << renderMilliseconds / 1000.0 << "\n";

    require(peak > 20.0e-6,
            "actual MIDI processor output must exceed the 20 uPa diagnostic floor");
    require(rms > 0.0, "actual MIDI processor output RMS must be non-zero");

    processor.releaseResources();
    return 0;
}
