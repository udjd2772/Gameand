#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "physics/CoupledPianoCourse.h"
#include "physics/ModalPiano.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>

class GameandAudioProcessor final : public juce::AudioProcessor
{
public:
    // The production voice capacity is fixed at 256 and must never be reduced
    // or changed by workload heuristics or user-selectable settings.
    static constexpr std::size_t maximumPolyphony = 256;
    static constexpr std::array<std::size_t, 1> polyphonyChoices {{ 256 }};
    void setPolyphony(std::size_t voices) noexcept;
    std::size_t getPolyphony() const noexcept
    {
        return configuredPolyphony.load(std::memory_order_relaxed);
    }
    // Read after processBlock() returns; exposes the actual number of active
    // MIDI voices for deterministic integration tests and offline diagnostics.
    std::size_t activeVoiceCountForDiagnostics() const noexcept
    {
        return activeVoiceCount;
    }
    bool lastBridgePortSolveConverged() const noexcept
    {
        return bridgePortSolveConverged;
    }
    int lastBridgePortSolveIterations() const noexcept
    {
        return bridgePortSolveIterations;
    }
    double lastBridgePortSolveResidualNewtons() const noexcept
    {
        return bridgePortSolveResidualNewtons;
    }
    int lastBlockBridgePortSolveFailureSamples() const noexcept
    {
        return blockBridgePortSolveFailureSamples;
    }
    int lastBlockMaximumBridgePortSolveIterations() const noexcept
    {
        return blockMaximumBridgePortSolveIterations;
    }
    double lastBlockBridgePortWorkResidualJoules() const noexcept
    {
        return blockMaximumBridgePortWorkResidualJoules;
    }
    double lastBlockBridgePortWorkRelativeResidual() const noexcept
    {
        return blockMaximumBridgePortWorkRelativeResidual;
    }
    double bridgePortSolveMeanIterationsSincePrepare() const noexcept
    {
        return bridgePortSolveSampleCountSincePrepare > 0
            ? static_cast<double>(totalBridgePortSolveIterationsSincePrepare)
                / static_cast<double>(bridgePortSolveSampleCountSincePrepare)
            : 0.0;
    }
    int bridgePortSolveMaximumIterationsSincePrepare() const noexcept
    {
        return maximumBridgePortSolveIterationsSincePrepare;
    }
    std::uint64_t bridgePortSolveFailureSamplesSincePrepare() const noexcept
    {
        return bridgePortSolveFailureSampleCountSincePrepare;
    }
    double bridgePortWorkRelativeResidualSincePrepare() const noexcept
    {
        return maximumBridgePortWorkRelativeResidualSincePrepare;
    }
    double bridgePortWorkResidualJoulesSincePrepare() const noexcept
    {
        return maximumBridgePortWorkResidualJoulesSincePrepare;
    }
    static constexpr std::size_t courseBridgeVelocityCaptureCapacity = 65536;
    // Configure before prepareToPlay(); disabled by default in normal operation.
    void setCourseBridgeVelocityCaptureEnabled(bool enabled) noexcept
    {
        courseBridgeVelocityCaptureEnabled = enabled;
        if (!enabled)
            courseBridgeVelocityCaptureCount = 0;
    }
    std::size_t courseBridgeVelocityCaptureSampleCount() const noexcept
    {
        return courseBridgeVelocityCaptureCount;
    }
    double courseBridgeVelocityCaptureSample(std::size_t index) const noexcept
    {
        return index < courseBridgeVelocityCaptureCount
            ? courseBridgeVelocityCapture[index] : 0.0;
    }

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

    std::atomic<std::size_t> configuredPolyphony { 256 };
    std::array<Voice, voiceCount> voices {};
    // Fixed workspace for replaying active courses during the simultaneous
    // eight-port force solve. No allocation or locking occurs in processBlock.
    std::array<gameand::physics::CoupledPianoCourse, voiceCount> couplingTrialCourses {};
    gameand::physics::Soundboard::BridgeZoneForces previousBridgePortForceGuess {};
    using BridgePortInverseResidualJacobian = std::array<
        gameand::physics::Soundboard::BridgeZoneForces,
        gameand::physics::Soundboard::bridgeZoneCount>;
    // Retain the inverse residual Jacobian across adjacent samples while the
    // active course/contact set is unchanged. It is algebraic solver state,
    // not additional physical state.
    BridgePortInverseResidualJacobian inverseBridgePortResidualJacobian {};
    bool bridgePortInverseResidualJacobianValid = false;
    bool bridgePortSolveConverged = true;
    int bridgePortSolveIterations = 0;
    double bridgePortSolveResidualNewtons = 0.0;
    int blockBridgePortSolveFailureSamples = 0;
    int blockMaximumBridgePortSolveIterations = 0;
    double blockMaximumBridgePortWorkResidualJoules = 0.0;
    double blockMaximumBridgePortWorkRelativeResidual = 0.0;
    std::uint64_t totalBridgePortSolveIterationsSincePrepare = 0;
    std::uint64_t bridgePortSolveSampleCountSincePrepare = 0;
    int maximumBridgePortSolveIterationsSincePrepare = 0;
    std::uint64_t bridgePortSolveFailureSampleCountSincePrepare = 0;
    double maximumBridgePortWorkResidualJoulesSincePrepare = 0.0;
    double maximumBridgePortWorkRelativeResidualSincePrepare = 0.0;
    bool courseBridgeVelocityCaptureEnabled = false;
    std::array<double, courseBridgeVelocityCaptureCapacity> courseBridgeVelocityCapture {};
    std::size_t courseBridgeVelocityCaptureCount = 0;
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
