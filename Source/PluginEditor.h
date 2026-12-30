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
    struct Tile { int note; int frame; bool flip; int velPct;
                  bool operator== (const Tile& o) const
                  { return note == o.note && frame == o.frame
                        && flip == o.flip && velPct == o.velPct; } };
    std::vector<Tile> shownTiles; // sorted by note; empty = idle frame
    std::map<int, float> smoothY;  // note -> smoothed tile centre Y (px)

    juce::Slider fineSlider, releaseSlider, gainSlider, motionSlider;
    juce::Slider hpfSlider, lpfSlider, driveSlider, delaySlider;
    juce::Label fineLabel, releaseLabel, gainLabel, motionLabel;
    juce::Label hpfLabel, lpfLabel, driveLabel, delayLabel, noteLabel;
    juce::ToggleButton rootLockButton { "Root Lock" };
    juce::ToggleButton loopButton { "Loop" };
    juce::ComboBox flipBox, reverseBox;
    juce::Label flipLabel, reverseLabel;

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<SliderAtt> fineAtt, releaseAtt, gainAtt, motionAtt;
    std::unique_ptr<SliderAtt> hpfAtt, lpfAtt, driveAtt, delayAtt;
    std::unique_ptr<ButtonAtt> rootLockAtt, loopAtt;
    std::unique_ptr<ComboAtt> flipAtt, reverseAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FAGakkiEditor)
};
