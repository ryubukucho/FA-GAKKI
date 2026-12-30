#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class FAGakkiEditor : public juce::AudioProcessorEditor,
                              private juce::Timer
{
public:
    explicit FAGakkiEditor(FAGakkiProcessor& p);
    ~FAGakkiEditor() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;

    FAGakkiProcessor& proc;
    // (note, frameIndex) per shown tile, sorted by note; empty = idle frame
    std::vector<std::pair<int,int>> shownTiles;

    juce::Slider rootSlider, fineSlider, releaseSlider, gainSlider;
    juce::Label rootLabel, fineLabel, releaseLabel, gainLabel, noteLabel;
    juce::ToggleButton loopButton { "Loop" };

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAtt> rootAtt, fineAtt, releaseAtt, gainAtt;
    std::unique_ptr<ButtonAtt> loopAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FAGakkiEditor)
};
