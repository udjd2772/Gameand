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
        voice.string.reset();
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

    // A first-order piano scale: speaking length shortens with pitch. The
    // linear density is solved from the stiff-string dispersion relation so
    // the first inharmonic partial remains close to the requested MIDI pitch.
    gameand::physics::StiffString::Parameters p;
    p.lengthMetres = std::clamp(1.75 * std::pow(2.0, (48.0 - static_cast<double>(note)) / 36.0),
                                0.18, 1.75);
    p.tensionNewtons = 700.0;
    p.bendingStiffnessNm2 = 8.0e-5;
    const auto targetFrequency = 440.0 * std::pow(2.0, (static_cast<double>(note) - 69.0) / 12.0);
    const auto waveNumber = juce::MathConstants<double>::pi / p.lengthMetres;
    const auto omega = juce::MathConstants<double>::twoPi * targetFrequency;
    const auto k2 = waveNumber * waveNumber;
    p.linearDensityKgPerMetre = (p.tensionNewtons * k2
        + p.bendingStiffnessNm2 * k2 * k2) / (omega * omega);
    p.strikePosition = 0.13;
    p.sigma0PerSecond = 0.9;
    p.sigma1MetresSquaredPerSecond = 1.5e-5;

    if (!selected->string.prepare(currentSampleRate, p))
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
        {
            voice.string.release();
            voice.samplesUntilRetire = static_cast<int>(currentSampleRate * 5.0);
        }
    }
}

double GameandAudioProcessor::renderVoiceMix() noexcept
{
    double mix = 0.0;
    for (auto& voice : voices)
    {
        if (!voice.active)
            continue;

        mix += voice.string.renderOneSample();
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

    // This is still a temporary string-velocity monitor, not radiated
    // sound pressure. Keep the mapping linear: a saturating waveshaper here
    // creates harmonics and can turn solver faults into harsh electronic noise.
    // Calibrate this gain only after the dynamic bridge/soundboard is connected.
    return mix * 0.02;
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
