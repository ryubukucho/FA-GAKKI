#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

// Neural DSP-inspired look: charcoal panels, flat minimal controls,
// rotary amp-style knobs, restrained white/grey typography.
struct FAGakkiLookAndFeel : juce::LookAndFeel_V4
{
    FAGakkiLookAndFeel()
    {
        setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffd8d8dc));
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour(juce::Label::textColourId, juce::Colour(0xffa8a8b0));
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff26262a));
        setColour(juce::ComboBox::textColourId, juce::Colour(0xffececf0));
        setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff3a3a40));
        setColour(juce::ComboBox::arrowColourId, juce::Colour(0xffa8a8b0));
        setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff1e1e22));
        setColour(juce::PopupMenu::textColourId, juce::Colour(0xffececf0));
        setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff34343c));
        setColour(juce::ToggleButton::textColourId, juce::Colour(0xffd8d8dc));
    }
    juce::Font getLabelFont(juce::Label&) override
    {
        return juce::Font(juce::FontOptions(11.0f)).withExtraKerningFactor(0.08f);
    }
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float, float,
                          juce::Slider& slider) override
    {
        // Knob shaped as the male symbol: ring + arrow. The arrow tip is
        // the pointer; value 0 points straight up, sweeping clockwise.
        auto bounds = juce::Rectangle<float>((float) x, (float) y,
                                             (float) width, (float) height)
                          .reduced(3.0f);
        float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        auto centre = bounds.getCentre();
        const float halfPi = juce::MathConstants<float>::halfPi;
        double defNorm = slider.getNormalisableRange().convertTo0to1(
            slider.getDoubleClickReturnValue());
        float angle = -halfPi + (sliderPos - (float) defNorm)
                      * juce::MathConstants<float>::pi * 1.5f;
        juce::Point<float> dir(std::cos(angle), std::sin(angle));
        juce::Point<float> perp(-dir.y, dir.x);
        bool hot = slider.isMouseOverOrDragging();
        juce::Colour ink = hot ? juce::Colours::white : juce::Colour(0xffd8d8dc);
        juce::Colour accent = juce::Colour(0xff00c2d1);

        // Faint full-range guide arc
        juce::Path guide;
        float a0 = -halfPi - (float) defNorm
                   * juce::MathConstants<float>::pi * 1.5f;
        guide.addCentredArc(centre.x, centre.y, radius * 0.97f, radius * 0.97f,
                            0.0f, a0,
                            a0 + juce::MathConstants<float>::pi * 1.5f, true);
        auto groupColour = juce::Colour(
            (juce::uint32) (int) slider.getProperties()
                .getWithDefault("groupColour", (int) 0xff00c2d1));
        g.setColour(groupColour.withAlpha(0.35f));
        g.strokePath(guide, juce::PathStrokeType(1.6f));

        // Ring (double circle like the reference mark)
        auto ringCentre = centre - dir * radius * 0.26f;
        float ringR = radius * 0.42f;
        g.setColour(ink);
        g.drawEllipse(juce::Rectangle<float>(ringR * 2, ringR * 2)
                          .withCentre(ringCentre),
                      radius * 0.15f);
        g.setColour(hot ? groupColour : groupColour.withAlpha(0.65f));
        g.drawEllipse(juce::Rectangle<float>(ringR * 1.36f, ringR * 1.36f)
                          .withCentre(ringCentre),
                      radius * 0.07f);

        // Arrow shaft + head, tip at the value direction
        auto tip = centre + dir * radius * 1.0f;
        float headLen = radius * 0.62f;
        auto headBase = tip - dir * headLen;
        auto shaftStart = ringCentre + dir * ringR * 0.72f;
        g.setColour(ink);
        g.drawLine({ shaftStart, headBase + dir * radius * 0.04f },
                   radius * 0.13f);
        juce::Path head;
        head.addTriangle(tip, headBase + perp * headLen * 0.44f,
                         headBase - perp * headLen * 0.44f);
        g.fillPath(head);
        if (hot)
        {
            g.setColour(accent.withAlpha(0.9f));
            g.fillEllipse(juce::Rectangle<float>(5.0f, 5.0f).withCentre(tip));
        }
    }
    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float, float,
                          juce::Slider::SliderStyle, juce::Slider& slider) override
    {
        auto track = juce::Rectangle<float>((float) x, y + height * 0.5f - 1.5f,
                                            (float) width, 3.0f);
        g.setColour(juce::Colour(0xff34343c));
        g.fillRoundedRectangle(track, 1.5f);
        g.setColour(juce::Colour(0xff00c2d1));
        g.fillRoundedRectangle(track.withRight(sliderPos), 1.5f);
        float r = slider.isMouseOverOrDragging() ? 7.0f : 5.5f;
        auto thumb = juce::Rectangle<float>(r * 2, r * 2)
                         .withCentre({ sliderPos, y + height * 0.5f });
        g.setColour(juce::Colour(0xffececf0));
        g.fillEllipse(thumb);
    }
    void drawComboBox(juce::Graphics& g, int width, int height, bool,
                      int, int, int, int, juce::ComboBox& box) override
    {
        auto bounds = juce::Rectangle<float>(0, 0, (float) width, (float) height);
        g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle(bounds, 4.0f);
        g.setColour(box.findColour(juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);
        juce::Path arrow;
        float ax = width - 15.0f, ay = height * 0.5f;
        arrow.addTriangle(ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
        g.setColour(box.findColour(juce::ComboBox::arrowColourId));
        g.fillPath(arrow);
    }
    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool highlighted, bool) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
        bool on = button.getToggleState();
        g.setColour(on ? juce::Colour(0xff0e3a42) : juce::Colour(0xff26262a));
        g.fillRoundedRectangle(bounds, 4.0f);
        g.setColour(on ? juce::Colour(0xff00c2d1)
                       : juce::Colour(highlighted ? 0xff55555e : 0xff3a3a40));
        g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);
        g.setColour(on ? juce::Colours::white : juce::Colour(0xffa8a8b0));
        g.setFont(juce::Font(juce::FontOptions(11.0f)).boldened()
                      .withExtraKerningFactor(0.06f));
        g.drawText(button.getButtonText().toUpperCase(), bounds,
                   juce::Justification::centred);
    }
};

class FAGakkiEditor : public juce::AudioProcessorEditor,
                              private juce::Timer
{
public:
    explicit FAGakkiEditor(FAGakkiProcessor& p);
    ~FAGakkiEditor() override { setLookAndFeel(nullptr); }

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;

    FAGakkiProcessor& proc;
    FAGakkiLookAndFeel lookAndFeel;
    struct Tile { int note; int frame; bool flip; int velPct; bool kime;
                  int assetIdx;
                  bool operator== (const Tile& o) const
                  { return note == o.note && frame == o.frame
                        && flip == o.flip && velPct == o.velPct
                        && kime == o.kime && assetIdx == o.assetIdx; } };
    std::vector<Tile> shownTiles; // sorted by note; empty = idle frame
    std::map<int, float> smoothY;  // note -> smoothed tile centre Y (px)

    // Visualizer state
    struct VizNote { int note; int64_t startSample; int64_t endSample; // -1 = held
                     float vel; bool flip; bool hitFired; bool kime;
                     bool shattered = false; int assetIdx = 0; };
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
    juce::Slider fxFreqSlider, beatFxSlider;
    juce::Label fxFreqLabel, beatFxLabel;
    float beatPulse() const
    {
        double ppq = proc.hostPlaying.load()
            ? proc.hostPpq.load()
            : proc.totalSamples.load() / 48000.0
                  * proc.hostBpm.load() / 60.0;
        double frac = ppq - std::floor(ppq);
        return (float) std::pow(1.0 - frac, 2.2);
    }
    float beatScale() const
    {
        float amt = proc.apvts.getRawParameterValue("beatFx")->load();
        return 1.0f + amt * 0.38f * beatPulse();
    }
    juce::Label vizYLabel, vizZoomLabel;
    juce::ToggleButton autoCamButton { "Auto Cam" };
    juce::ComboBox assetBox;
    juce::ToggleButton assetRandomButton { "Random" };
    juce::ToggleButton bgButton { "BG" };
    juce::ToggleButton cutoutButton { "Cutout" };
    juce::TextButton swatches[6];
    static juce::Colour bgColourFor(int idx)
    {
        static const juce::Colour cols[] = {
            juce::Colour(0xff0000ff), juce::Colour(0xff00c000),
            juce::Colour(0xffff00ff), juce::Colours::black,
            juce::Colours::white, juce::Colour(0xffffff00) };
        return cols[juce::jlimit(0, 5, idx)];
    }
    float autoYaw = 0.0f, autoPitch = 0.0f, autoY = 0.0f, autoZoom = 1.0f;
    float autoOffX = 0.0f, autoOffY = 0.0f;
    int lastDisplayMode = -1;
    juce::Rectangle<int> groupRects[3];

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<SliderAtt> fineAtt, releaseAtt, gainAtt, motionAtt;
    std::unique_ptr<SliderAtt> hpfAtt, lpfAtt, driveAtt, delayAtt;
    std::unique_ptr<ButtonAtt> rootLockAtt, loopAtt;
    std::unique_ptr<ComboAtt> flipAtt, reverseAtt, displayAtt, scrollAtt;
    std::unique_ptr<SliderAtt> vizSpeedAtt, camYawAtt, camPitchAtt;
    std::unique_ptr<SliderAtt> vizYAtt, vizZoomAtt, fxFreqAtt, beatFxAtt;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<ButtonAtt> autoCamAtt, assetRandomAtt, bgAtt, cutoutAtt;
    std::unique_ptr<ComboAtt> assetAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FAGakkiEditor)
};
