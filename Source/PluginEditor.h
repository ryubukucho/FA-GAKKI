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
    struct Tile { int note; int frame; bool flip; int velPct; bool kime;
                  bool operator== (const Tile& o) const
                  { return note == o.note && frame == o.frame
                        && flip == o.flip && velPct == o.velPct
                        && kime == o.kime; } };
    std::vector<Tile> shownTiles; // sorted by note; empty = idle frame
    std::map<int, float> smoothY;  // note -> smoothed tile centre Y (px)

    // Visualizer state
    struct VizNote { int note; int64_t startSample; int64_t endSample; // -1 = held
                     float vel; bool flip; bool hitFired; bool kime;
                     bool shattered = false; };
    std::map<uint64_t, VizNote> vizNotes;
    int lastEventRead = 0;
    struct Particle { float x, y, vx, vy, life; juce::Colour colour; };
    struct Ring { float x, y, radius, life; juce::Colour colour; };
    std::vector<Ring> rings;
    struct Shard { juce::Image img; float x, y, vx, vy, rot, vr, life, w, h; };
    std::vector<Shard> shards;
    std::vector<Particle> particles;
    void pollEvents();
    void paintVisualizer(juce::Graphics& g, juce::Rectangle<int> area);
    void paintSpace(juce::Graphics& g, juce::Rectangle<int> area);

    juce::Slider fineSlider, releaseSlider, gainSlider, motionSlider;
    juce::Slider hpfSlider, lpfSlider, driveSlider, delaySlider;
    juce::Label fineLabel, releaseLabel, gainLabel, motionLabel;
    juce::Label hpfLabel, lpfLabel, driveLabel, delayLabel, noteLabel;
    juce::ToggleButton rootLockButton { "Root Lock" };
    juce::ToggleButton loopButton { "Loop" };
    juce::ComboBox flipBox, reverseBox, displayBox, scrollBox;
    juce::Label flipLabel, reverseLabel, displayLabel, scrollLabel;
    juce::Slider vizSpeedSlider, camYawSlider, camPitchSlider;
    juce::Label vizSpeedLabel, camYawLabel, camPitchLabel;
    juce::Slider vizYSlider, vizZoomSlider;
    juce::Label vizYLabel, vizZoomLabel;
    juce::ToggleButton autoCamButton { "Auto Cam" };
    float autoYaw = 0.0f, autoPitch = 0.0f, autoY = 0.0f, autoZoom = 1.0f;
    int lastDisplayMode = -1;

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<SliderAtt> fineAtt, releaseAtt, gainAtt, motionAtt;
    std::unique_ptr<SliderAtt> hpfAtt, lpfAtt, driveAtt, delayAtt;
    std::unique_ptr<ButtonAtt> rootLockAtt, loopAtt;
    std::unique_ptr<ComboAtt> flipAtt, reverseAtt, displayAtt, scrollAtt;
    std::unique_ptr<SliderAtt> vizSpeedAtt, camYawAtt, camPitchAtt;
    std::unique_ptr<SliderAtt> vizYAtt, vizZoomAtt;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<ButtonAtt> autoCamAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FAGakkiEditor)
};
