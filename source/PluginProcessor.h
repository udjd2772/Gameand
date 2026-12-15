#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "physics/StiffString.h"
#include "physics/PassiveStringBridge.h"
#include "physics/ModalPiano.h"

#include <array>
#include <cstdint>

class GameandAudioProcessor final : public juce::AudioProcessor
{
public:
    GameandAudioProcessor();
    ~GameandAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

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
    const juce::String getProgramName(int) override { return "Single String Rebuild Diagnostic"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

private:
    static constexpr std::size_t voiceCount = 6;
    struct Voice
    {
        std::array<gameand::physics::StiffString, 3> strings;
        std::array<gameand::physics::PassiveStringBridge, 3> bridges;
        int activeStringCount = 0;
        int note = -1;
        int samplesUntilRetire = 0;
        std::uint64_t age = 0;
        bool active = false;
    };

    void noteOn(int note, float velocity) noexcept;
    void noteOff(int note) noexcept;
    double renderVoiceMix() noexcept;

    std::array<Voice, voiceCount> voices {};
    gameand::physics::Soundboard soundboard;
    double currentSampleRate = 44100.0;
    std::uint64_t voiceAge = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GameandAudioProcessor)
};
