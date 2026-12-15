#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <cmath>

GameandAudioProcessor::GameandAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

void GameandAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate;
    voiceAge = 0;
    for (auto& voice : voices)
    {
        voice.active = false;
        voice.note = -1;
        voice.samplesUntilRetire = 0;
        voice.age = 0;
    }
}

void GameandAudioProcessor::releaseResources()
{
    for (auto& voice : voices)
        voice.active = false;
}

bool GameandAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo();
}

void GameandAudioProcessor::noteOn(int note, float velocity) noexcept
{
    if (note < 0 || note > 127 || velocity <= 0.0f || !std::isfinite(velocity))
        return;

    Voice* selected = nullptr;
    for (auto& voice : voices)
    {
        if (!voice.active)
        {
            selected = &voice;
            break;
        }
    }
    if (selected == nullptr)
        selected = &*std::min_element(voices.begin(), voices.end(),
            [](const Voice& a, const Voice& b) { return a.age < b.age; });

    // This first rebuild gate deliberately isolates one physical speaking
    // string per MIDI note. No provisional soundboard, resonator bank, EQ,
    // sampled tone, or synthetic harmonic layer is allowed in this path.
    constexpr double pi = 3.1415926535897932384626433832795;
    constexpr double tension = 700.0;
    constexpr double bendingStiffness = 0.0003; // provisional until scale calibration
    const auto targetFrequency = 440.0 * std::pow(
        2.0, (static_cast<double>(note) - 69.0) / 12.0);
    const auto normalizedPitch = std::clamp((static_cast<double>(note) - 21.0) / 87.0,
                                            0.0, 1.0);
    const auto length = std::clamp(
        1.75 * std::pow(2.0, (48.0 - static_cast<double>(note)) / 36.0),
        0.18, 1.75);
    const auto waveNumber = pi / length;
    const auto k2 = waveNumber * waveNumber;
    const auto omega = 2.0 * pi * targetFrequency;

    gameand::physics::StiffString::Parameters p;
    p.lengthMetres = length;
    p.tensionNewtons = tension;
    p.bendingStiffnessNm2 = bendingStiffness;
    p.linearDensityKgPerMetre = (tension * k2
        + bendingStiffness * k2 * k2) / (omega * omega);
    p.sigma0PerSecond = 1.2;
    p.sigma1MetresSquaredPerSecond = 0.00002;
    p.hammerMassKg = 0.008;
    p.feltStiffness = 2.0e8;
    p.feltExponent = 2.5;
    p.feltRelaxationSeconds = 0.00025; // provisional Stulov model-II alpha; requires hammer calibration
    p.strikePosition = 0.125 + 0.015 * normalizedPitch;

    if (!selected->string.prepare(currentSampleRate, p))
        return;

    const auto hammerVelocity = 0.55 + 4.0 * static_cast<double>(velocity);
    selected->string.strike(hammerVelocity);
    selected->note = note;
    selected->samplesUntilRetire = 0;
    selected->age = ++voiceAge;
    selected->active = true;
}

void GameandAudioProcessor::noteOff(int note) noexcept
{
    for (auto& voice : voices)
    {
        if (voice.active && voice.note == note && voice.samplesUntilRetire == 0)
        {
            voice.string.release();
            voice.samplesUntilRetire = static_cast<int>(currentSampleRate * 5.0);
        }
    }
}

double GameandAudioProcessor::renderVoiceMix() noexcept
{
    double sum = 0.0;
    for (auto& voice : voices)
    {
        if (!voice.active)
            continue;

        sum += voice.string.renderOneSample();

        if (voice.samplesUntilRetire > 0)
        {
            --voice.samplesUntilRetire;
            if (voice.samplesUntilRetire == 0)
            {
                voice.active = false;
                voice.note = -1;
            }
        }
    }

    // Fixed output calibration only. It does not create partials or alter
    // the string spectrum; level calibration will follow measured renders.
    return sum * 0.01;
}

void GameandAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const auto numSamples = buffer.getNumSamples();
    const auto numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0)
    {
        midi.clear();
        return;
    }

    std::array<float*, 2> output {};
    for (int channel = 0; channel < std::min(numChannels, 2); ++channel)
        output[static_cast<std::size_t>(channel)] = buffer.getWritePointer(channel);

    auto renderRange = [&](int begin, int end)
    {
        for (int sample = begin; sample < end; ++sample)
        {
            const auto value = static_cast<float>(renderVoiceMix());
            for (int channel = 0; channel < std::min(numChannels, 2); ++channel)
                output[static_cast<std::size_t>(channel)][sample] = value;
        }
    };

    int cursor = 0;
    for (const auto metadata : midi)
    {
        const auto eventSample = std::clamp(metadata.samplePosition, cursor, numSamples);
        renderRange(cursor, eventSample);
        const auto message = metadata.getMessage();
        if (message.isNoteOff())
            noteOff(message.getNoteNumber());
        else if (message.isNoteOn())
            noteOn(message.getNoteNumber(), message.getFloatVelocity());
        cursor = eventSample;
    }
    renderRange(cursor, numSamples);
    midi.clear();
}

juce::AudioProcessorEditor* GameandAudioProcessor::createEditor()
{
    return new GameandAudioProcessorEditor(*this);
}

void GameandAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    destData.reset();
}

void GameandAudioProcessor::setStateInformation(const void*, int) {}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GameandAudioProcessor();
}
