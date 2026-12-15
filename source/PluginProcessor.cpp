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
    soundboard.prepare(sampleRate);
    soundboard.reset();
    for (auto& voice : voices)
    {
        voice.active = false;
        voice.note = -1;
        voice.samplesUntilRetire = 0;
        voice.age = 0;
        voice.string.reset();
    }
}

void GameandAudioProcessor::releaseResources()
{
    for (auto& voice : voices)
        voice.active = false;
    soundboard.reset();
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

    const auto targetFrequency = 440.0 * std::pow(
        2.0, (static_cast<double>(note) - 69.0) / 12.0);
    const auto normalizedPitch = std::clamp((static_cast<double>(note) - 21.0) / 87.0,
                                            0.0, 1.0);

    gameand::physics::ModalString::Parameters p;
    p.sampleRate = currentSampleRate;
    p.lengthMetres = std::clamp(
        1.75 * std::pow(2.0, (48.0 - static_cast<double>(note)) / 36.0),
        0.18, 1.75);
    p.fundamentalHz = targetFrequency;
    p.tensionNewtons = 700.0;
    p.inharmonicity = 0.00008 + 0.00042 * normalizedPitch * normalizedPitch;
    p.strikePosition = 0.13;
    p.hammerWidthMetres = 0.006 + 0.003 * normalizedPitch;
    p.hammerMassKg = 0.008;
    p.feltStiffnessNPerM15 = 420000.0 + 180000.0 * normalizedPitch;
    p.feltDampingNsPerM15 = 10.0 + 4.0 * normalizedPitch;
    p.sigma0PerSecond = 0.42 + 0.18 * normalizedPitch;
    p.sigma1Seconds = 1.2e-7;

    const auto waveNumber = juce::MathConstants<double>::pi / p.lengthMetres;
    const auto k2 = waveNumber * waveNumber;
    const auto omega = juce::MathConstants<double>::twoPi * targetFrequency;
    const auto ei = p.inharmonicity * p.tensionNewtons
                  * p.lengthMetres * p.lengthMetres
                  / (juce::MathConstants<double>::pi * juce::MathConstants<double>::pi);
    p.linearDensityKgPerMetre = (p.tensionNewtons * k2 + ei * k2 * k2)
                              / (omega * omega);

    if (!selected->string.prepare(p))
        return;

    selected->string.strike(0.55 + 4.0 * static_cast<double>(velocity));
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
            voice.samplesUntilRetire = static_cast<int>(currentSampleRate * 5.0);
    }
}

double GameandAudioProcessor::renderVoiceMix() noexcept
{
    for (auto& voice : voices)
    {
        if (!voice.active)
            continue;

        const auto bridgeForce = voice.string.renderBridgeForce();
        const auto keyPosition = std::clamp(
            (static_cast<double>(voice.note) - 21.0) / 87.0, 0.0, 1.0);
        soundboard.addBridgeForce(bridgeForce, keyPosition);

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

    // Each string now drives the spatial plate modes at its own bridge location.
    // The scalar remains provisional output calibration, not a tone generator.
    return soundboard.render() * 20.0;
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
