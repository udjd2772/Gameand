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
    sustainPedalDown = false;
    for (auto& voice : voices)
    {
        voice.active = false;
        voice.note = -1;
        voice.samplesUntilRetire = 0;
        voice.age = 0;
        voice.pendingRelease = false;
    }
}

void GameandAudioProcessor::releaseResources()
{
    soundboard.reset();
    sustainPedalDown = false;
    for (auto& voice : voices)
    {
        voice.active = false;
        voice.note = -1;
        voice.samplesUntilRetire = 0;
        voice.pendingRelease = false;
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

    constexpr double pi = 3.1415926535897932384626433832795;
    constexpr double steelYoungsModulusPa = 2.0e11;
    const auto coreDiameterMetres = scale->steelCoreDiameterMm * 0.001;
    const auto coreSecondMoment = pi * std::pow(coreDiameterMetres, 4.0) / 64.0;
    const auto bendingStiffness = steelYoungsModulusPa * coreSecondMoment;
    const auto effectiveTension = gameand::physics::PianoScale::tensionForFundamental(
        *scale, bendingStiffness);
    if (effectiveTension <= 0.0)
        return;

    gameand::physics::CoupledPianoCourse::Parameters parameters;
    parameters.sampleRate = currentSampleRate;
    parameters.stringCount = static_cast<std::size_t>(scale->stringsPerNote);
    // Budget modal partials to an approximately 8 kHz course bandwidth. Bass
    // notes retain more modes; treble notes retain fewer. This keeps the
    // coupled solver's per-sample work bounded while the soundboard handles
    // the radiated spectrum.
    parameters.modeLimit = static_cast<std::size_t>(std::clamp(
        static_cast<int>(std::floor(8000.0 / scale->frequencyHz)), 2,
        static_cast<int>(gameand::physics::CoupledPianoCourse::maximumModesPerString)));
    parameters.hammerMassKg = 0.008;
    parameters.hammerGapMetres = 0.002;
    parameters.feltStiffnessNPerM = 2.0e8;
    parameters.feltExponent = 2.5;
    parameters.bridgeMassKg = 0.12;
    parameters.bridgeAngularFrequency = 2.0 * pi
        * (125.0 + 1.35 * static_cast<double>(note));
    parameters.bridgeLossPerSecond = 0.65;
    parameters.damperPositionFraction = 0.70;
    parameters.damperDampingNsPerM = 0.025;

    for (std::size_t i = 0; i < parameters.stringCount; ++i)
    {
        auto& string = parameters.strings[i];
        string.lengthMetres = scale->speakingLengthMm * 0.001;
        string.tensionNewtons = effectiveTension;
        string.linearDensityKgPerMetre = scale->linearDensityGramsPerMetre * 0.001;
        string.bendingStiffnessNm2 = bendingStiffness;
        string.sigma0PerSecond = 0.4;
        string.sigma1MetresSquaredPerSecond = 0.00002;
        string.strikePosition = scale->hammerDistanceMm / scale->speakingLengthMm;
        const auto centre = 0.5 * static_cast<double>(parameters.stringCount - 1);
        string.detuningRatio = 1.0
            + (static_cast<double>(i) - centre) * 0.00035;
    }

    selected->active = false;
    selected->note = -1;
    selected->samplesUntilRetire = 0;
    selected->pendingRelease = false;
    if (!selected->course.prepare(parameters))
        return;

    selected->course.strike(0.55 + 4.0 * static_cast<double>(velocity));
    selected->note = note;
    selected->age = ++voiceAge;
    selected->active = true;
}

void GameandAudioProcessor::noteOff(int note) noexcept
{
    for (auto& voice : voices)
    {
        if (!voice.active || voice.note != note || voice.samplesUntilRetire > 0)
            continue;

        if (sustainPedalDown)
        {
            voice.pendingRelease = true;
            continue;
        }

        // The top register is modelled without a damper; lower notes engage
        // the course's spatial point-damper when their key is released.
        if (note <= 92)
            voice.course.release();
        voice.samplesUntilRetire = static_cast<int>(
            currentSampleRate * (note <= 92 ? 5.0 : 10.0));
    }
}



double GameandAudioProcessor::renderVoiceMix() noexcept
{
    for (auto& voice : voices)
    {
        if (!voice.active)
            continue;

        (void) voice.course.renderOneSample();
        const auto keyPosition = static_cast<double>(voice.note - 21) / 87.0;
        soundboard.addBridgeForce(voice.course.bridgeDriveForceNewtons(), keyPosition);

        if (voice.samplesUntilRetire > 0)
        {
            --voice.samplesUntilRetire;
            if (voice.samplesUntilRetire == 0)
            {
                voice.active = false;
                voice.note = -1;
                voice.pendingRelease = false;
            }
        }
    }

    // The course uses one shared hammer and one moving bridge coordinate for
    // its one/two/three strings. Its generalized bridge load drives the global
    // reduced-order soundboard; feedback from board mobility into the bridge
    // remains a separate, unvalidated coupling stage.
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
        if (message.isController() && message.getControllerNumber() == 64)
        {
            const auto pedalDown = message.getControllerValue() >= 64;
            if (sustainPedalDown && !pedalDown)
            {
                for (auto& voice : voices)
                {
                    if (!voice.active || !voice.pendingRelease)
                        continue;
                    if (voice.note <= 92)
                        voice.course.release();
                    voice.samplesUntilRetire = static_cast<int>(
                        currentSampleRate * (voice.note <= 92 ? 5.0 : 10.0));
                    voice.pendingRelease = false;
                }
            }
            sustainPedalDown = pedalDown;
        }
        else if (message.isNoteOff())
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
