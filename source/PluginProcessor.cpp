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
        voice.activeStringCount = 0;
        for (auto& bridge : voice.bridges) bridge.reset();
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
        voice.activeStringCount = 0;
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

    // Use the published Estonia-Minion string mensura instead of inventing
    // length and density from the MIDI equal-tempered target pitch.
    // Wound-string bending stiffness is approximated from the steel core only;
    // the winding's composite stiffness and per-string tuning offsets remain
    // explicit calibration work rather than fabricated measurements.
    constexpr double pi = 3.1415926535897932384626433832795;
    constexpr double steelYoungsModulusPa = 2.0e11;
    const auto coreDiameterMetres = scale->steelCoreDiameterMm * 0.001;
    const auto coreSecondMoment = pi * std::pow(coreDiameterMetres, 4.0) / 64.0;

    gameand::physics::StiffString::Parameters p;
    p.lengthMetres = scale->speakingLengthMm * 0.001;
    p.linearDensityKgPerMetre = scale->linearDensityGramsPerMetre * 0.001;
    p.bendingStiffnessNm2 = steelYoungsModulusPa * coreSecondMoment;
    // The published table's nominal tension is not exactly consistent with
    // its declared note frequency (A4 would otherwise render at ~442.8 Hz).
    // Solve for an effective tension using the table pitch and the same
    // stiff-string dispersion term used by the model. The source table value
    // remains intact as provenance; this is a pitch-constrained model value.
    p.tensionNewtons = gameand::physics::PianoScale::tensionForFundamental(
        *scale, p.bendingStiffnessNm2);
    if (p.tensionNewtons <= 0.0)
        return;
    p.sigma0PerSecond = 1.2;
    p.sigma1MetresSquaredPerSecond = 0.00002;
    p.hammerMassKg = 0.008;
    p.feltStiffness = 2.0e8;
    p.feltExponent = 2.5;
    p.feltRelaxationSeconds = 0.00025; // provisional; requires hammer force/compression fitting
    p.strikePosition = scale->hammerDistanceMm / scale->speakingLengthMm;

    selected->active = false;
    selected->note = -1;
    selected->activeStringCount = 0;
    selected->activeStringCount = scale->stringsPerNote;
    for (int i = 0; i < selected->activeStringCount; ++i)
    {
        if (!selected->strings[static_cast<std::size_t>(i)].prepare(currentSampleRate, p))
        {
            selected->activeStringCount = 0;
            return;
        }
        gameand::physics::PassiveStringBridge::Parameters bridgeParameters;
        bridgeParameters.sampleRate = currentSampleRate;
        // Provisional stability/test parameters only; no measured piano bridge
        // mobility fit is available yet, so this is not a calibrated timbre.
        bridgeParameters.modalMassKg = 0.12;
        bridgeParameters.angularFrequency = 2.0 * pi * (125.0 + 1.35 * static_cast<double>(note));
        bridgeParameters.couplingStiffnessNPerM = 1200.0;
        bridgeParameters.couplingDampingNsPerM = 0.35;
        bridgeParameters.lossPerSecond = 0.65;
        if (!selected->bridges[static_cast<std::size_t>(i)].prepare(bridgeParameters))
        {
            selected->activeStringCount = 0;
            return;
        }
    }

    const auto hammerVelocity = 0.55 + 4.0 * static_cast<double>(velocity);
    for (int i = 0; i < selected->activeStringCount; ++i)
        selected->strings[static_cast<std::size_t>(i)].strike(hammerVelocity);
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
            for (int i = 0; i < voice.activeStringCount; ++i)
                voice.strings[static_cast<std::size_t>(i)].release();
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

        for (int i = 0; i < voice.activeStringCount; ++i)
        {
            auto& string = voice.strings[static_cast<std::size_t>(i)];
            auto& bridge = voice.bridges[static_cast<std::size_t>(i)];
            (void) string.renderOneSample(bridge);
            // Transfer the actual string-to-bridge interaction load into the
            // spatial soundboard model. This is still a one-way board load:
            // soundboard mobility feedback into the bridge remains a required
            // next stage and the board constants are provisional.
            const auto keyPosition = static_cast<double>(voice.note - 21) / 87.0;
            soundboard.addBridgeForce(string.lastBridgeForceAverageNewtons(), keyPosition);
        }

        if (voice.samplesUntilRetire > 0)
        {
            --voice.samplesUntilRetire;
            if (voice.samplesUntilRetire == 0)
            {
                voice.active = false;
                voice.note = -1;
                voice.activeStringCount = 0;
            }
        }
    }

    // Render one shared soundboard after accumulating all active bridge loads.
    // Output is reduced far-field acoustic pressure in pascals at a 1 m reference
    // distance. It is not calibrated to a measured piano; plate parameters remain
    // provisional and the model omits soundboard mobility feedback into the bridge.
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
