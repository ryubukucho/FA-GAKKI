#include "PluginEditor.h"

static constexpr int controlHeight = 176;

FAGakkiEditor::FAGakkiEditor(FAGakkiProcessor& p)
    : AudioProcessorEditor(&p), proc(p)
{
    auto setupSlider = [this](juce::Slider& s, juce::Label& l, const juce::String& text)
    {
        s.setSliderStyle(juce::Slider::LinearHorizontal);
        s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 56, 20);
        addAndMakeVisible(s);
        l.setText(text, juce::dontSendNotification);
        l.attachToComponent(&s, true);
        addAndMakeVisible(l);
    };
    setupSlider(fineSlider, fineLabel, "Fine ct");
    setupSlider(motionSlider, motionLabel, "Motion");
    setupSlider(releaseSlider, releaseLabel, "Release");
    setupSlider(hpfSlider, hpfLabel, "HPF");
    setupSlider(gainSlider, gainLabel, "Gain dB");
    setupSlider(lpfSlider, lpfLabel, "LPF");
    setupSlider(driveSlider, driveLabel, "Drive");
    setupSlider(delaySlider, delayLabel, "Delay");

    addAndMakeVisible(rootLockButton);
    addAndMakeVisible(loopButton);
    auto setupCombo = [this](juce::ComboBox& box, juce::Label& l,
                             const juce::String& text,
                             const juce::StringArray& items)
    {
        box.addItemList(items, 1);
        addAndMakeVisible(box);
        l.setText(text, juce::dontSendNotification);
        l.attachToComponent(&box, true);
        addAndMakeVisible(l);
    };
    setupCombo(flipBox, flipLabel, "Flip", { "Off", "Alternate", "Always" });
    setupCombo(reverseBox, reverseLabel, "Reverse", { "Off", "Video", "Audio+Video" });
    addAndMakeVisible(noteLabel);
    noteLabel.setJustificationType(juce::Justification::centredRight);

    fineAtt = std::make_unique<SliderAtt>(proc.apvts, "fineCents", fineSlider);
    motionAtt = std::make_unique<SliderAtt>(proc.apvts, "motion", motionSlider);
    releaseAtt = std::make_unique<SliderAtt>(proc.apvts, "release", releaseSlider);
    hpfAtt = std::make_unique<SliderAtt>(proc.apvts, "hpf", hpfSlider);
    gainAtt = std::make_unique<SliderAtt>(proc.apvts, "gain", gainSlider);
    lpfAtt = std::make_unique<SliderAtt>(proc.apvts, "lpf", lpfSlider);
    driveAtt = std::make_unique<SliderAtt>(proc.apvts, "drive", driveSlider);
    delayAtt = std::make_unique<SliderAtt>(proc.apvts, "delayMix", delaySlider);
    rootLockAtt = std::make_unique<ButtonAtt>(proc.apvts, "rootLock", rootLockButton);
    loopAtt = std::make_unique<ButtonAtt>(proc.apvts, "loop", loopButton);
    flipAtt = std::make_unique<ComboAtt>(proc.apvts, "flipMode", flipBox);
    reverseAtt = std::make_unique<ComboAtt>(proc.apvts, "reverseMode", reverseBox);

    setResizable(true, true);
    setResizeLimits(480, 380, 1600, 1200);
    setSize(760, 600);
    startTimerHz(60);
}

void FAGakkiEditor::timerCallback()
{
    std::vector<Tile> tiles;
    for (int i = 0; i < FAGakkiProcessor::maxVoices; ++i)
    {
        int note = proc.voiceNote[i].load();
        if (note < 0) continue;
        double pos = proc.voicePos[i].load();
        if (proc.voiceReverse[i].load())
            pos = juce::jmax(0.0, proc.asset.duration - pos);
        tiles.push_back({ note, proc.asset.frameIndexAt(pos),
                          proc.voiceFlip[i].load(),
                          (int) (proc.voiceVel[i].load() * 100.0f) });
    }
    std::sort(tiles.begin(), tiles.end(),
              [](const Tile& a, const Tile& b) { return a.note < b.note; });
    if (tiles != shownTiles)
    {
        shownTiles = tiles;
        repaint();
    }
    int note = proc.currentNote.load();
    noteLabel.setText(note >= 0 ? juce::MidiMessage::getMidiNoteName(note, true, true, 4)
                                : juce::String(),
                      juce::dontSendNotification);
}

void FAGakkiEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff14161a));
    auto area = getLocalBounds().reduced(10);
    auto videoArea = area.removeFromTop(area.getHeight() - controlHeight);
    const float motion = proc.apvts.getRawParameterValue("motion")->load();

    auto drawFrame = [this, &g, motion](int frameIdx, juce::Rectangle<int> cell,
                                        bool flip, int note, float vel)
    {
        if (frameIdx < 0 || frameIdx >= (int) proc.asset.frames.size())
            return;
        auto img = proc.asset.frames[(size_t) frameIdx];
        auto dest = cell.toFloat().reduced(1.0f);
        float scale = juce::jmin(dest.getWidth() / (float) img.getWidth(),
                                 dest.getHeight() / (float) img.getHeight());
        // Motion: pitch moves the tile vertically, velocity zooms it.
        float zoom = 1.0f + motion * vel * 0.35f;
        float w = img.getWidth() * scale * zoom;
        float h = img.getHeight() * scale * zoom;
        float yOff = -juce::jlimit(-1.0f, 1.0f, (note - 60) / 24.0f)
                     * motion * dest.getHeight() * 0.30f;
        auto r = juce::Rectangle<float>(w, h)
                     .withCentre(dest.getCentre().translated(0.0f, yOff));
        juce::Graphics::ScopedSaveState save(g);
        g.reduceClipRegion(cell);
        float sx = r.getWidth() / (float) img.getWidth();
        float sy = r.getHeight() / (float) img.getHeight();
        auto transform = flip
            ? juce::AffineTransform::scale(-sx, sy).translated(r.getRight(), r.getY())
            : juce::AffineTransform::scale(sx, sy).translated(r.getX(), r.getY());
        g.drawImageTransformed(img, transform);
    };

    if (shownTiles.empty())
    {
        if (! proc.asset.frames.empty())
            drawFrame(0, videoArea, false, 60, 0.0f);
        else
        {
            g.setColour(juce::Colours::grey);
            g.drawText("No video asset", videoArea, juce::Justification::centred);
        }
        return;
    }

    // One tile per sounding note (chords tile up), sorted low -> high.
    int n = (int) shownTiles.size();
    int cols = (int) std::ceil(std::sqrt((double) n));
    int rows = (n + cols - 1) / cols;
    int cellW = videoArea.getWidth() / cols;
    int cellH = videoArea.getHeight() / rows;
    for (int i = 0; i < n; ++i)
    {
        int r = i / cols, c = i % cols;
        int inRow = juce::jmin(cols, n - r * cols);
        int xOff = (videoArea.getWidth() - inRow * cellW) / 2;
        auto& t = shownTiles[(size_t) i];
        drawFrame(t.frame,
                  { videoArea.getX() + xOff + c * cellW,
                    videoArea.getY() + r * cellH, cellW, cellH },
                  t.flip, t.note, t.velPct / 100.0f);
    }
}

void FAGakkiEditor::resized()
{
    auto area = getLocalBounds().reduced(10);
    area.removeFromTop(area.getHeight() - controlHeight);

    auto top = area.removeFromTop(30);
    rootLockButton.setBounds(top.removeFromLeft(110));
    loopButton.setBounds(top.removeFromLeft(70));
    flipBox.setBounds(top.removeFromLeft(150).withTrimmedLeft(44));
    reverseBox.setBounds(top.removeFromLeft(190).withTrimmedLeft(62));
    noteLabel.setBounds(top);

    auto sliderRow = [&area](juce::Slider& a, juce::Slider& b)
    {
        auto row = area.removeFromTop(34);
        a.setBounds(row.removeFromLeft(row.getWidth() / 2).withTrimmedLeft(70));
        b.setBounds(row.withTrimmedLeft(70));
    };
    sliderRow(fineSlider, motionSlider);
    sliderRow(releaseSlider, hpfSlider);
    sliderRow(gainSlider, lpfSlider);
    sliderRow(driveSlider, delaySlider);
}
