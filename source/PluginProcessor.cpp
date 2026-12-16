#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "physics/PianoScale.h"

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
    soundboard.prepare(sampleRate);
    soundboard.reset();
    voiceAge = 0;
    for (auto& voice : voices)
    {
        voice.active = false;
        voice.course.reset();
        voice.note = -1;
        voice.samplesUntilRetire = 0;
        voice.age = 0;
    }
}

void GameandAudioProcessor::releaseResources()
{
    soundboard.reset();
    for (auto& voice : voices)
    {
        voice.active = false;
        voice.course.reset();
    }
}

bool GameandAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo();
}

void GameandAudioProcessor::noteOn(int note, float velocity) noexcept
{
    if (velocity <= 0.0f || !std::isfinite(velocity))
        return;

    const auto* scale = gameand::physics::PianoScale::find(note);
    if (scale == nullptr)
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

    // One hammer and one shared bridge coordinate drive the complete 1/2/3-string
    // course. The scale's per-key mensura supplies speaking length, density,
    // strike point, and string count; no per-string detuning is invented.
    constexpr double pi = 3.1415926535897932384626433832795;
    constexpr double steelYoungsModulusPa = 2.0e11;
    const auto coreDiameterMetres = scale->steelCoreDiameterMm * 0.001;
    const auto coreSecondMoment = pi * std::pow(coreDiameterMetres, 4.0) / 64.0;
    const auto bendingStiffness = steelYoungsModulusPa * coreSecondMoment;
    const auto tension = gameand::physics::PianoScale::tensionForFundamental(
        *scale, bendingStiffness);
    if (!std::isfinite(tension) || tension <= 0.0)
        return;

    gameand::physics::CoupledPianoCourse::Parameters p;
    p.sampleRate = currentSampleRate;
    p.stringCount = static_cast<std::size_t>(scale->stringsPerNote);
    p.hammerMassKg = 0.008;
    p.hammerGapMetres = 0.002;
    p.feltStiffnessNPerM = 2.0e8;
    p.feltExponent = 2.5;
    p.feltRelaxationSeconds = 0.00025; // provisional rate-dependent felt term
    p.bridgeMassKg = 0.12; // provisional test prior; not a measured bridge fit
    p.bridgeAngularFrequency = 2.0 * pi * (125.0 + 1.35 * static_cast<double>(note));
    p.bridgeLossPerSecond = 0.65; // provisional until measured bridge mobility is fitted
    for (std::size_t i = 0; i < p.stringCount; ++i)
    {
        auto& string = p.strings[i];
        string.lengthMetres = scale->speakingLengthMm * 0.001;
        string.tensionNewtons = tension;
        string.linearDensityKgPerMetre = scale->linearDensityGramsPerMetre * 0.001;
        string.bendingStiffnessNm2 = bendingStiffness;
        string.sigma0PerSecond = 1.2;
        string.sigma1MetresSquaredPerSecond = 0.00002;
        string.strikePosition = scale->hammerDistanceMm / scale->speakingLengthMm;
        string.detuningRatio = 1.0;
    }

    selected->active = false;
    selected->note = -1;
    selected->samplesUntilRetire = 0;
    if (!selected->course.prepare(p))
        return;
    selected->course.strike(0.55 + 4.0 * static_cast<double>(velocity));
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
            voice.course.release();
            voice.samplesUntilRetire = static_cast<int>(currentSampleRate * 5.0);
        }
    }
}

double GameandAudioProcessor::renderVoiceMix() noexcept
{
    for (auto& voice : voices)
    {
        if (!voice.active)
            continue;

        (void) voice.course.renderOneSample();
        // Feed the shared-course bridge reaction into the spatial modal bank.
        // The board remains one-way here: measured board mobility feedback and
        // modal residues must be fitted before reciprocal production coupling.
        const auto keyPosition = static_cast<double>(voice.note - 21) / 87.0;
        soundboard.addBridgeForce(voice.course.bridgeDriveForceNewtons(), keyPosition);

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

    // Shared soundboard receives all active course bridge loads for this sample.
    return soundboard.render();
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

    // Soundboard::render() returns acoustic pressure in pascals. Align
    // 1 Pa (approximately 94 dB SPL) to -18 dBFS, a conservative studio
    // reference level that preserves headroom for coherent multi-note sums.
    // This is a unit conversion/calibration, not a limiter or per-chord
    // normalizer; the physical pressure sum remains linear and unclipped.
    constexpr double pascalsToFullScale = 0.12589254117941673; // -18 dBFS / Pa
    auto renderRange = [&](int begin, int end)
    {
        for (int sample = begin; sample < end; ++sample)
        {
            const auto pressurePascals = renderVoiceMix();
            const auto value = static_cast<float>(
                pressurePascals * pascalsToFullScale);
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
