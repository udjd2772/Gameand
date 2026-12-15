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
    g.drawText("MIDI instrument path: CONNECTED", 52, 136, 500, 30, juce::Justification::left);
    g.setFont(juce::FontOptions(14.0f));
    g.setColour(juce::Colour(0xffaeb8c6));
    g.drawText("88-key scale -> finite-difference stiff-string solver (soundboard not connected)", 52, 180, 700, 24,
               juce::Justification::left);
    g.drawText("MIDI note-on: nonlinear hammer/string contact   |   three-string courses where specified", 52, 214, 760, 24,
               juce::Justification::left);
    g.drawText("No recorded piano samples, SoundFonts, or prerecorded wavetables are used.", 52, 248, 760, 24,
               juce::Justification::left);
    g.setColour(juce::Colour(0xffffc56b));
    g.drawText("NOT YET A PIANO RELEASE: bridge feedback, soundboard and acoustic radiation are missing.",
               52, 300, 760, 48, juce::Justification::left);
    g.setColour(juce::Colour(0xffaeb8c6));
    g.drawText("Please review pitch, attack, sustain, release, loudness and CPU load by ear.", 52, 370, 760, 24,
               juce::Justification::left);
}

void GameandAudioProcessorEditor::resized()
{
    juce::ignoreUnused(processor);
}
