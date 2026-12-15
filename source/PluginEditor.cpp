#include "PluginEditor.h"

GameandAudioProcessorEditor::GameandAudioProcessorEditor(GameandAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(900, 520);
}

void GameandAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff171a20));
    g.setColour(juce::Colour(0xfff1eee6));
    g.setFont(juce::FontOptions(26.0f, juce::Font::bold));
    g.drawText("GAMEAND", 28, 22, 300, 42, juce::Justification::left);
    g.setFont(juce::FontOptions(14.0f));
    g.setColour(juce::Colour(0xffaeb8c6));
    g.drawText("PHYSICAL MODELING GRAND PIANO — LISTENING PROTOTYPE", 30, 62, 650, 24,
               juce::Justification::left);
    g.setColour(juce::Colour(0xff343b46));
    g.fillRoundedRectangle(28.0f, 112.0f, 844.0f, 330.0f, 12.0f);
    g.setColour(juce::Colour(0xfff1eee6));
    g.setFont(juce::FontOptions(18.0f, juce::Font::bold));
    g.drawText("MIDI instrument path: STRING <-> BRIDGE COUPLING CONNECTED", 52, 136, 700, 30, juce::Justification::left);
    g.setFont(juce::FontOptions(14.0f));
    g.setColour(juce::Colour(0xffaeb8c6));
    g.drawText("88-key scale -> coupled string modes -> shared hammer/bridge -> modal soundboard", 52, 180, 760, 24,
               juce::Justification::left);
    g.drawText("MIDI note-on: nonlinear hammer/string contact   |   bridge reaction feeds back into string", 52, 214, 800, 24,
               juce::Justification::left);
    g.drawText("No recorded piano samples, SoundFonts, or prerecorded wavetables are used.", 52, 248, 760, 24,
               juce::Justification::left);
    g.setColour(juce::Colour(0xffffc56b));
    g.drawText("ENGINE TEST ONLY: soundboard is reduced-order; soundboard-to-bridge feedback and acoustic calibration are incomplete.",
               52, 300, 760, 48, juce::Justification::left);
    g.setColour(juce::Colour(0xffaeb8c6));
    g.drawText("Output: reduced far-field sound pressure at 1.5 m; measured piano calibration is pending.", 52, 370, 790, 24,
               juce::Justification::left);
}

void GameandAudioProcessorEditor::resized()
{
    juce::ignoreUnused(processor);
}
