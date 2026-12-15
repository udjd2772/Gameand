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
    g.drawText("PHYSICAL MODELING GRAND PIANO", 30, 62, 400, 24, juce::Justification::left);
    g.setColour(juce::Colour(0xff343b46));
    g.fillRoundedRectangle(28.0f, 112.0f, 844.0f, 330.0f, 12.0f);
    g.setColour(juce::Colour(0xfff1eee6));
    g.setFont(juce::FontOptions(18.0f, juce::Font::bold));
    g.drawText("Physical engine initialization", 52, 136, 400, 30, juce::Justification::left);
    g.setFont(juce::FontOptions(14.0f));
    g.setColour(juce::Colour(0xffaeb8c6));
    g.drawText("Stage 0 — buildable application shell. Sample playback is deliberately absent.", 52, 178, 760, 28, juce::Justification::left);
    g.drawText("Next: stiff-string wave propagation, nonlinear hammer contact, coupled string courses and soundboard modes.", 52, 212, 760, 48, juce::Justification::left);
}

void GameandAudioProcessorEditor::resized()
{
    juce::ignoreUnused(processor);
}
