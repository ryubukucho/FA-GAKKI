#include "PluginEditor.h"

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
    setupSlider(rootSlider, rootLabel, "Root");
    setupSlider(fineSlider, fineLabel, "Fine ct");
    setupSlider(releaseSlider, releaseLabel, "Release");
    setupSlider(gainSlider, gainLabel, "Gain dB");
    addAndMakeVisible(loopButton);
    addAndMakeVisible(noteLabel);
    noteLabel.setJustificationType(juce::Justification::centredRight);

    rootAtt = std::make_unique<SliderAtt>(proc.apvts, "rootNote", rootSlider);
    fineAtt = std::make_unique<SliderAtt>(proc.apvts, "fineCents", fineSlider);
    releaseAtt = std::make_unique<SliderAtt>(proc.apvts, "release", releaseSlider);
    gainAtt = std::make_unique<SliderAtt>(proc.apvts, "gain", gainSlider);
    loopAtt = std::make_unique<ButtonAtt>(proc.apvts, "loop", loopButton);

    setResizable(true, true);
    setResizeLimits(400, 320, 1600, 1200);
    setSize(720, 520);
    startTimerHz(60);
}

void FAGakkiEditor::timerCallback()
{
    std::vector<std::pair<int,int>> tiles;
    for (int i = 0; i < FAGakkiProcessor::maxVoices; ++i)
    {
        int note = proc.voiceNote[i].load();
        if (note >= 0)
            tiles.emplace_back(note,
                proc.asset.frameIndexAt(proc.voicePos[i].load()));
    }
    std::sort(tiles.begin(), tiles.end());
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
    auto videoArea = area.removeFromTop(area.getHeight() - 158);

    auto drawFrame = [this, &g](int frameIdx, juce::Rectangle<int> cell)
    {
        if (frameIdx < 0 || frameIdx >= (int) proc.asset.frames.size())
            return;
        auto img = proc.asset.frames[(size_t) frameIdx];
        auto dest = cell.toFloat().reduced(1.0f);
        float scale = juce::jmin(dest.getWidth() / (float) img.getWidth(),
                                 dest.getHeight() / (float) img.getHeight());
        auto r = juce::Rectangle<float>(img.getWidth() * scale, img.getHeight() * scale)
                     .withCentre(dest.getCentre());
        g.drawImage(img, r, juce::RectanglePlacement::fillDestination);
    };

    if (shownTiles.empty())
    {
        if (! proc.asset.frames.empty())
            drawFrame(0, videoArea);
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
        // centre the last row if it is not full
        int inRow = juce::jmin(cols, n - r * cols);
        int xOff = (videoArea.getWidth() - inRow * cellW) / 2;
        drawFrame(shownTiles[(size_t) i].second,
                  { videoArea.getX() + xOff + c * cellW,
                    videoArea.getY() + r * cellH, cellW, cellH });
    }
}

void FAGakkiEditor::resized()
{
    auto area = getLocalBounds().reduced(10);
    area.removeFromTop(area.getHeight() - 158);
    auto row = [&area](int h) { return area.removeFromTop(h).withTrimmedLeft(70); };
    rootSlider.setBounds(row(28));
    fineSlider.setBounds(row(28));
    releaseSlider.setBounds(row(28));
    gainSlider.setBounds(row(28));
    auto bottom = area.removeFromTop(28);
    loopButton.setBounds(bottom.removeFromLeft(90));
    noteLabel.setBounds(bottom);
}
