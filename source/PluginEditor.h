#pragma once
#include "PluginProcessor.h"

class GameandAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit GameandAudioProcessorEditor(GameandAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    GameandAudioProcessor& processor;
    juce::Label polyphonyLabel;
    juce::ComboBox polyphonySelector;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GameandAudioProcessorEditor)
};
