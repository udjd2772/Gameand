#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "physics/CoupledPianoCourse.h"
#include "physics/ModalPiano.h"

#include <array>
#include <cstdint>
#include <memory>

class GameandAudioProcessor final : public juce::AudioProcessor
{
public:
    // Product ceiling: 32-bit floating-point audio, 384 kHz, 256 simultaneous voices.
    // This is a capacity target; real-time performance is gated separately by Windows tests.
    static constexpr std::size_t maximumPolyphony = 256;

    GameandAudioProcessor();
    ~GameandAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock(juce::AudioBuffer<double>&, juce::MidiBuffer&) override;
    bool supportsDoublePrecisionProcessing() const override { return true; }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Gameand Physical Piano"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "88-Key Physical Piano Prototype"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

private:
    static constexpr std::size_t voiceCount = maximumPolyphony;
    struct Voice
    {
        gameand::physics::CoupledPianoCourse course;
        int note = -1;
        int samplesUntilRetire = 0;
        std::uint64_t age = 0;
        bool active = false;
        bool keyDown = false;
    };

    void noteOn(int note, float velocity) noexcept;
    void noteOff(int note) noexcept;
    double renderVoiceMix() noexcept;
    template <typename Sample>
    void processBlockImpl(juce::AudioBuffer<Sample>&, juce::MidiBuffer&);

    std::array<Voice, voiceCount> voices {};
    // Keep the sample loop proportional to active voices, not configured capacity.
    std::array<std::size_t, voiceCount> activeVoiceIndices {};
    std::size_t activeVoiceCount = 0;
    // Key-specific coupled-course eigenfrequency solve is performed at prepare time,
    // never in the real-time MIDI event callback.
    std::array<double, 88> preparedKeyTensions {};
    std::unique_ptr<std::array<gameand::physics::CoupledPianoCourse, 88>> preparedCourses;
    gameand::physics::Soundboard soundboard;
    double currentSampleRate = 44100.0;
    std::uint64_t voiceAge = 0;
    double sustainPedalAmount = 0.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GameandAudioProcessor)
};
