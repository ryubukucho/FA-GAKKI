#include "PluginEditor.h"

static constexpr int controlHeight = 222;
static constexpr int headerHeight = 40;

FAGakkiEditor::FAGakkiEditor(FAGakkiProcessor& p)
    : AudioProcessorEditor(&p), proc(p)
{
    setLookAndFeel(&lookAndFeel);
    auto setupSlider = [this](juce::Slider& s, juce::Label& l, const juce::String& text)
    {
        s.setSliderStyle(juce::Slider::LinearHorizontal);
        s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 56, 20);
        addAndMakeVisible(s);
        l.setText(text, juce::dontSendNotification);
        l.attachToComponent(&s, true);
        addAndMakeVisible(l);
    };
    auto setupKnob = [this](juce::Slider& s, juce::Label& l,
                            const juce::String& text, double def = 0.0,
                            int cc = 0, juce::uint32 colour = 0xff00c2d1)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setDoubleClickReturnValue(true, def);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 16);
        s.getProperties().set("groupColour", (int) colour);
        addAndMakeVisible(s);
        l.setText(text.toUpperCase() + "\nCC" + juce::String(cc),
                  juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(l);
    };
    setupKnob(fineSlider, fineLabel, "Fine", 22.0, 20, 0xff00c2d1);
    setupKnob(motionSlider, motionLabel, "Motion", 0.85, 27, 0xffffc233);
    setupKnob(releaseSlider, releaseLabel, "Release", 80.0, 21, 0xff00c2d1);
    setupKnob(hpfSlider, hpfLabel, "HPF", 20.0, 23, 0xffff2ea6);
    setupKnob(gainSlider, gainLabel, "Gain", 0.0, 22, 0xff00c2d1);
    setupKnob(lpfSlider, lpfLabel, "LPF", 20000.0, 24, 0xffff2ea6);
    setupKnob(driveSlider, driveLabel, "Drive", 0.0, 25, 0xffff2ea6);
    setupKnob(delaySlider, delayLabel, "Delay", 0.0, 26, 0xffff2ea6);
    setupKnob(fxFreqSlider, fxFreqLabel, "FX Freq", 0.5, 28, 0xffffc233);
    setupKnob(beatFxSlider, beatFxLabel, "Beat FX", 0.0, 29, 0xffffc233);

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
    setupCombo(displayBox, displayLabel, "Display", { "Tiles", "Visualizer", "3D Space" });
    setupCombo(scrollBox, scrollLabel, "Scroll", { "Vertical", "Horizontal" });
    setupSlider(vizSpeedSlider, vizSpeedLabel, "Viz Spd");
    setupSlider(camYawSlider, camYawLabel, "Cam Yaw");
    setupSlider(camPitchSlider, camPitchLabel, "Cam Pitch");
    setupSlider(vizYSlider, vizYLabel, "Viz Y");
    setupSlider(vizZoomSlider, vizZoomLabel, "Viz Zoom");
    addAndMakeVisible(autoCamButton);
    assetBox.addItemList(FAGakkiProcessor::assetNames(), 1);
    addAndMakeVisible(assetBox);
    addAndMakeVisible(assetRandomButton);
    addAndMakeVisible(bgButton);
    addAndMakeVisible(cutoutButton);
    for (int i = 0; i < 6; ++i)
    {
        swatches[i].setColour(juce::TextButton::buttonColourId,
                              bgColourFor(i));
        swatches[i].onClick = [this, i] {
            if (auto* param = proc.apvts.getParameter("bgColor"))
                param->setValueNotifyingHost(param->convertTo0to1((float) i));
        };
        addAndMakeVisible(swatches[i]);
    }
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
    displayAtt = std::make_unique<ComboAtt>(proc.apvts, "displayMode", displayBox);
    scrollAtt = std::make_unique<ComboAtt>(proc.apvts, "scrollDir", scrollBox);
    vizSpeedAtt = std::make_unique<SliderAtt>(proc.apvts, "vizSpeed", vizSpeedSlider);
    camYawAtt = std::make_unique<SliderAtt>(proc.apvts, "camYaw", camYawSlider);
    camPitchAtt = std::make_unique<SliderAtt>(proc.apvts, "camPitch", camPitchSlider);
    vizYAtt = std::make_unique<SliderAtt>(proc.apvts, "vizY", vizYSlider);
    vizZoomAtt = std::make_unique<SliderAtt>(proc.apvts, "vizZoom", vizZoomSlider);
    autoCamAtt = std::make_unique<ButtonAtt>(proc.apvts, "autoCam", autoCamButton);
    assetAtt = std::make_unique<ComboAtt>(proc.apvts, "assetChoice", assetBox);
    assetRandomAtt = std::make_unique<ButtonAtt>(proc.apvts, "assetRandom",
                                                 assetRandomButton);
    bgAtt = std::make_unique<ButtonAtt>(proc.apvts, "bgOn", bgButton);
    cutoutAtt = std::make_unique<ButtonAtt>(proc.apvts, "cutout", cutoutButton);
    fxFreqAtt = std::make_unique<SliderAtt>(proc.apvts, "fxFreq", fxFreqSlider);
    beatFxAtt = std::make_unique<SliderAtt>(proc.apvts, "beatFx", beatFxSlider);

    setResizable(true, true);
    setResizeLimits(480, 380, 1600, 1200);
    setSize(760, 688);
    startTimerHz(60);
}

void FAGakkiEditor::pollEvents()
{
    int write = proc.eventWrite.load();
    if (write - lastEventRead > FAGakkiProcessor::maxEvents)
        lastEventRead = write - FAGakkiProcessor::maxEvents;
    for (; lastEventRead < write; ++lastEventRead)
    {
        auto& e = proc.events[lastEventRead % FAGakkiProcessor::maxEvents];
        uint64_t serial = e.serial.load();
        if (e.kind.load() == 1)
            vizNotes[serial] = { e.note.load(), e.atSample.load(), -1,
                                 e.vel.load(), e.flip.load(), false,
                                 e.kime.load(), false, e.assetIdx.load() };
        else if (auto it = vizNotes.find(serial); it != vizNotes.end())
            it->second.endSample = e.atSample.load();
    }
    int64_t now = proc.totalSamples.load();
    for (auto it = vizNotes.begin(); it != vizNotes.end();)
    {
        if (it->second.endSample >= 0
            && now - it->second.startSample > 48000 * 10)
            it = vizNotes.erase(it);
        else
            ++it;
    }
}

void FAGakkiEditor::timerCallback()
{
    pollEvents();
    int mode = (int) proc.apvts.getRawParameterValue("displayMode")->load();
    if (mode != lastDisplayMode)
    {
        lastDisplayMode = mode;
        bool is3d = mode == 2, isViz = mode == 1;
        camYawSlider.setVisible(is3d);   camYawLabel.setVisible(is3d);
        camPitchSlider.setVisible(is3d); camPitchLabel.setVisible(is3d);
        vizYSlider.setVisible(isViz);    vizYLabel.setVisible(isViz);
        vizZoomSlider.setVisible(isViz); vizZoomLabel.setVisible(isViz);
        autoCamButton.setVisible(is3d || isViz);
        scrollBox.setVisible(isViz); scrollLabel.setVisible(isViz);
    }
    {
        bool bgOff = proc.apvts.getRawParameterValue("bgOn")->load() < 0.5f;
        for (auto& sw : swatches) sw.setVisible(bgOff);
    }
    // Auto camera: smoothly follow the pitch centroid of recent notes.
    if (proc.apvts.getRawParameterValue("autoCam")->load() > 0.5f
        && ! vizNotes.empty())
    {
        float sum = 0.0f; int count = 0;
        float lo = 1.0f, hi = 0.0f;
        int64_t now = proc.totalSamples.load();
        for (auto& [serial, vn] : vizNotes)
        {
            if (now - vn.startSample > 48000 * 6 / 5) continue;
            float t = juce::jlimit(0.0f, 1.0f, (vn.note - 36) / 48.0f);
            sum += t; ++count;
            lo = juce::jmin(lo, t); hi = juce::jmax(hi, t);
        }
        if (count > 0)
        {
            float centroid = sum / count;          // 0 low .. 1 high
            float spread = hi - lo;
            autoYaw   += ((centroid - 0.5f) * 1.1f - autoYaw) * 0.12f;
            autoPitch += ((centroid - 0.5f) * 0.7f - autoPitch) * 0.12f;
            autoY     += ((0.5f - centroid) * 0.9f - autoY) * 0.12f;
            float targetZoom = juce::jlimit(0.65f, 1.45f,
                                            0.82f / (spread + 0.30f));
            autoZoom  += (targetZoom - autoZoom) * 0.14f;
            // Offsets that put the pitch centroid dead centre.
            bool vertical = proc.apvts.getRawParameterValue("scrollDir")
                                ->load() < 0.5f;
            float targetOffX = vertical ? (0.5f - centroid) : 0.0f;
            float targetOffY = vertical ? 0.0f : (centroid - 0.5f);
            autoOffX += (targetOffX - autoOffX) * 0.20f;
            autoOffY += (targetOffY - autoOffY) * 0.20f;
        }
    }
    std::vector<Tile> tiles;
    for (int i = 0; i < FAGakkiProcessor::maxVoices; ++i)
    {
        int note = proc.voiceNote[i].load();
        if (note < 0) continue;
        double pos = proc.voicePos[i].load();
        if (proc.voiceReverse[i].load())
            pos = juce::jmax(0.0, proc.assetFor(proc.voiceAssetIdx[i].load()).duration - pos);
        int aIdx = proc.voiceAssetIdx[i].load();
        tiles.push_back({ note, proc.assetFor(aIdx).frameIndexAt(pos),
                          proc.voiceFlip[i].load(),
                          (int) (proc.voiceVel[i].load() * 100.0f),
                          proc.voiceKime[i].load(), aIdx });
    }
    std::sort(tiles.begin(), tiles.end(),
              [](const Tile& a, const Tile& b) { return a.note < b.note; });
    if (tiles != shownTiles)
        shownTiles = tiles;
    if (! shownTiles.empty()
        || proc.apvts.getRawParameterValue("displayMode")->load() > 0.5f)
        repaint(); // keep animating Y smoothing / visualizer scroll
    int note = proc.currentNote.load();
    noteLabel.setText(note >= 0 ? juce::MidiMessage::getMidiNoteName(note, true, true, 4)
                                : juce::String(),
                      juce::dontSendNotification);
}

void FAGakkiEditor::paint(juce::Graphics& g)
{
    {
        g.fillAll(juce::Colour(0xff161618));
        g.setColour(juce::Colour(0xff101012));
        g.fillRect(0, 0, getWidth(), headerHeight);
        // Header: title with neon underline.
        g.setColour(juce::Colours::white);
        g.setFont(juce::Font(juce::FontOptions(19.0f)).boldened()
                      .withExtraKerningFactor(0.10f));
        g.drawText("FA", 16, 6, 36, 28, juce::Justification::left);
        {
            auto c = juce::Point<float>(56.0f, 24.0f);
            g.setColour(juce::Colours::white);
            g.drawEllipse(juce::Rectangle<float>(13.0f, 13.0f).withCentre(c), 2.6f);
            auto tip = c + juce::Point<float>(11.0f, -11.0f);
            g.drawLine({ c + juce::Point<float>(4.0f, -4.0f), tip }, 2.6f);
            juce::Path head;
            head.addTriangle(tip, tip + juce::Point<float>(-8.0f, 0.5f),
                             tip + juce::Point<float>(-0.5f, 8.0f));
            g.fillPath(head);
        }
        g.setColour(juce::Colours::white);
        g.drawText("GAKKI", 72, 6, 120, 28, juce::Justification::left);
        g.setColour(juce::Colour(0xff8a8a92));
        g.setFont(juce::Font(juce::FontOptions(10.5f))
                      .withExtraKerningFactor(0.22f));
        g.drawText("DEEP DARK INSTRUMENTS", 182, 13, 300, 18,
                   juce::Justification::left);
        g.setColour(juce::Colour(0xff2c2c30));
        g.fillRect(0, headerHeight - 1, getWidth(), 1);
        // Control panel backdrop.
        auto panel = getLocalBounds().reduced(6)
                         .removeFromBottom(controlHeight + 8);
        g.setColour(juce::Colour(0xff1e1e21));
        g.fillRoundedRectangle(panel.toFloat(), 8.0f);
        g.setColour(juce::Colour(0xff2c2c30));
        g.drawRoundedRectangle(panel.toFloat().reduced(0.5f), 8.0f, 1.0f);
        const char* titles[3] = { "SOUND", "FX", "VISUAL" };
        const juce::Colour cols[3] = { juce::Colour(0xff00c2d1),
                                       juce::Colour(0xffff2ea6),
                                       juce::Colour(0xffffc233) };
        for (int i = 0; i < 3; ++i)
        {
            if (groupRects[i].isEmpty()) continue;
            g.setColour(cols[i].withAlpha(0.45f));
            g.drawRoundedRectangle(groupRects[i].toFloat(), 7.0f, 1.1f);
            g.setColour(cols[i]);
            g.setFont(juce::Font(juce::FontOptions(10.5f)).boldened()
                          .withExtraKerningFactor(0.18f));
            g.drawText(titles[i], groupRects[i].getX() + 8,
                       groupRects[i].getY() + 2, 90, 13,
                       juce::Justification::left);
        }
    }
    auto area = getLocalBounds().reduced(10);
    area.removeFromTop(headerHeight);
    auto videoArea = area.removeFromTop(area.getHeight() - controlHeight);
    const float motion = proc.apvts.getRawParameterValue("motion")->load();
    float displayMode = proc.apvts.getRawParameterValue("displayMode")->load();
    if (proc.apvts.getRawParameterValue("bgOn")->load() < 0.5f)
    {
        g.setColour(bgColourFor(
            (int) proc.apvts.getRawParameterValue("bgColor")->load()));
        g.fillRect(videoArea);
    }
    if (displayMode > 0.5f)
    {
        juce::Graphics::ScopedSaveState save(g);
        g.reduceClipRegion(videoArea);
        if (displayMode > 1.5f) paintSpace(g, videoArea);
        else                    paintVisualizer(g, videoArea);
        return;
    }

    constexpr int rollLow = 36, rollHigh = 84;
    auto rollY = [&](int note) {
        float t = juce::jlimit(0.0f, 1.0f, (note - rollLow) / (float) (rollHigh - rollLow));
        return videoArea.getBottom() - t * videoArea.getHeight();
    };
    auto drawFrame = [this, &g, motion, &rollY, &videoArea]
        (int frameIdx, juce::Rectangle<int> cell, bool flip, int note, float vel,
         bool fullRoll, int assetIdx)
    {
        const auto& asset = proc.assetFor(assetIdx);
        if (frameIdx < 0 || frameIdx >= (int) asset.frames.size())
            return;
        bool cut = proc.apvts.getRawParameterValue("cutout")->load() > 0.5f
                   && frameIdx < (int) asset.cutFrames.size();
        auto img = cut ? asset.cutFrames[(size_t) frameIdx]
                       : asset.frames[(size_t) frameIdx];
        auto dest = cell.toFloat().reduced(1.0f);
        float scale = juce::jmin(dest.getWidth() / (float) img.getWidth(),
                                 dest.getHeight() / (float) img.getHeight());
        float zoom = (1.0f + motion * (0.25f + vel * 0.75f)) * beatScale();
        if (fullRoll)
            scale *= 0.62f; // leave headroom so the vertical travel reads clearly
        float w = img.getWidth() * scale * zoom;
        float h = img.getHeight() * scale * zoom;
        // Piano-roll Y: pitch maps to height across the whole video area,
        // blended by Motion; smoothed so it glides dynamically.
        float targetY = dest.getCentreY();
        if (fullRoll)
            targetY = dest.getCentreY() + (rollY(note) - dest.getCentreY()) * motion;
        else
            targetY += -juce::jlimit(-1.0f, 1.0f, (note - 60) / 18.0f)
                       * motion * dest.getHeight() * 0.42f;
        float& sy = smoothY[note];
        if (sy == 0.0f) sy = targetY;
        sy += (targetY - sy) * 0.35f;
        auto r = juce::Rectangle<float>(w, h)
                     .withCentre({ dest.getCentreX(), sy });
        juce::Graphics::ScopedSaveState save(g);
        g.reduceClipRegion(videoArea);
        float sx = r.getWidth() / (float) img.getWidth();
        float syScale = r.getHeight() / (float) img.getHeight();
        float tilt = motion * juce::jlimit(-1.0f, 1.0f, (note - 60) / 20.0f)
                     * 0.45f * (flip ? -1.0f : 1.0f);
        auto transform = (flip
            ? juce::AffineTransform::scale(-sx, syScale).translated(r.getRight(), r.getY())
            : juce::AffineTransform::scale(sx, syScale).translated(r.getX(), r.getY()))
            .rotated(tilt, r.getCentreX(), r.getCentreY());
        g.drawImageTransformed(img, transform);
    };

    if (shownTiles.empty())
    {
        smoothY.clear();
        if (! proc.assets.empty() && ! proc.assets[0].frames.empty())
            drawFrame(0, videoArea, false, 60, 0.0f, false,
                      (int) proc.apvts.getRawParameterValue("assetChoice")->load());
        else
        {
            g.setColour(juce::Colours::grey);
            g.drawText("No video asset", videoArea, juce::Justification::centred);
        }
        return;
    }

    // One tile per sounding note (chords tile up), sorted low -> high.
    int n = (int) shownTiles.size();
    if (n == 1)
    {
        auto& t = shownTiles[0];
        drawFrame(t.frame, videoArea, t.flip, t.note, t.velPct / 100.0f, true, t.assetIdx);
        return;
    }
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
                  t.flip, t.note, t.velPct / 100.0f, false, t.assetIdx);
    }
}

void FAGakkiEditor::resized()
{
    auto area = getLocalBounds().reduced(10);
    area.removeFromTop(headerHeight);
    area.removeFromTop(area.getHeight() - controlHeight);

    auto top = area.removeFromTop(30);
    assetBox.setBounds(top.removeFromLeft(130));
    assetRandomButton.setBounds(top.removeFromLeft(84));
    rootLockButton.setBounds(top.removeFromLeft(110));
    loopButton.setBounds(top.removeFromLeft(70));
    flipBox.setBounds(top.removeFromLeft(150).withTrimmedLeft(44));
    reverseBox.setBounds(top.removeFromLeft(190).withTrimmedLeft(62));
    noteLabel.setBounds(top);

    {
        auto knobRow = area.removeFromTop(118);
        struct Group { juce::Slider* knobs[4]; juce::Label* labels[4]; int count; };
        Group groups[3] = {
            { { &fineSlider, &releaseSlider, &gainSlider, nullptr },
              { &fineLabel, &releaseLabel, &gainLabel, nullptr }, 3 },
            { { &hpfSlider, &lpfSlider, &driveSlider, &delaySlider },
              { &hpfLabel, &lpfLabel, &driveLabel, &delayLabel }, 4 },
            { { &motionSlider, &fxFreqSlider, &beatFxSlider, nullptr },
              { &motionLabel, &fxFreqLabel, &beatFxLabel, nullptr }, 3 },
        };
        int cellW = knobRow.getWidth() / 10;
        for (int gi = 0; gi < 3; ++gi)
        {
            auto groupArea = knobRow.removeFromLeft(cellW * groups[gi].count);
            groupRects[gi] = groupArea.reduced(3, 1);
            groupArea.removeFromTop(15); // group title space
            for (int i = 0; i < groups[gi].count; ++i)
            {
                auto cell = groupArea.removeFromLeft(cellW);
                groups[gi].labels[i]->setBounds(cell.removeFromTop(26));
                groups[gi].knobs[i]->setBounds(cell);
            }
        }
    }
    auto vizRow = area.removeFromTop(30);
    displayBox.setBounds(vizRow.removeFromLeft(210).withTrimmedLeft(58));
    scrollBox.setBounds(vizRow.removeFromLeft(190).withTrimmedLeft(52));
    cutoutButton.setBounds(vizRow.removeFromRight(76));
    bgButton.setBounds(vizRow.removeFromRight(52));
    for (int i = 5; i >= 0; --i)
        swatches[i].setBounds(vizRow.removeFromRight(22).reduced(2));
    autoCamButton.setBounds(vizRow.removeFromRight(96));
    vizSpeedSlider.setBounds(vizRow.withTrimmedLeft(64));
    auto camRow = area.removeFromTop(30);
    auto camLeft = camRow.removeFromLeft(area.getWidth() / 2);
    camYawSlider.setBounds(camLeft.withTrimmedLeft(64));
    vizYSlider.setBounds(camLeft.withTrimmedLeft(64));
    camPitchSlider.setBounds(camRow.withTrimmedLeft(70));
    vizZoomSlider.setBounds(camRow.withTrimmedLeft(70));
}


static void drawKimeBurst(juce::Graphics& g, float cx, float cy, float scale,
                          double tNow, float dirSign = 1.0f)
{
    // Effects backdrop: a giant glowing male symbol behind the tile,
    // slowly rotating and pulsing.
    float pulse = 1.0f + 0.10f * std::sin((float) tNow * 9.0f);
    float R = scale * 1.55f * pulse;
    float ang = dirSign * (float) tNow * 2.6f; // full spin, direction varies
    juce::Point<float> dir(std::cos(ang), std::sin(ang));
    juce::Point<float> perp(-dir.y, dir.x);
    juce::ColourGradient glow(juce::Colour(0xffffd54f).withAlpha(0.50f),
                              cx, cy, juce::Colour(0xffff2ea6).withAlpha(0.0f),
                              cx + R * 1.5f, cy, true);
    g.setGradientFill(glow);
    g.fillEllipse(juce::Rectangle<float>(R * 3.0f, R * 3.0f)
                      .withCentre({ cx, cy }));

    auto ringCentre = juce::Point<float>(cx, cy) - dir * R * 0.22f;
    float ringR = R * 0.58f;
    for (int pass = 0; pass < 3; ++pass)
    {
        float w = R * (0.30f - pass * 0.09f);
        g.setColour(pass == 2 ? juce::Colour(0xffffe082).withAlpha(0.95f)
                              : juce::Colour(0xffff2ea6).withAlpha(0.28f));
        g.drawEllipse(juce::Rectangle<float>(ringR * 2, ringR * 2)
                          .withCentre(ringCentre), w);
        auto tip = juce::Point<float>(cx, cy) + dir * R * 1.05f;
        float headLen = R * 0.62f;
        auto headBase = tip - dir * headLen;
        g.drawLine({ ringCentre + dir * ringR * 0.7f, headBase }, w);
        juce::Path head;
        head.addTriangle(tip, headBase + perp * headLen * (0.44f + pass * 0.10f),
                         headBase - perp * headLen * (0.44f + pass * 0.10f));
        g.fillPath(head);
    }
    // Sparkle rays around the symbol
    for (int i = 0; i < 12; ++i)
    {
        float a = (float) (tNow * 2.2) + i * juce::MathConstants<float>::pi / 6.0f;
        juce::Point<float> d(std::cos(a), std::sin(a));
        g.setColour(juce::Colour(0xffffd54f).withAlpha(0.55f));
        g.drawLine({ juce::Point<float>(cx, cy) + d * R * 1.15f,
                     juce::Point<float>(cx, cy) + d * R * (i % 2 ? 1.45f : 1.7f) },
                   2.2f);
    }
}

void FAGakkiEditor::paintVisualizer(juce::Graphics& g, juce::Rectangle<int> area)
{
    const bool vertical =
        proc.apvts.getRawParameterValue("scrollDir")->load() < 0.5f;
    const float speed = proc.apvts.getRawParameterValue("vizSpeed")->load();
    const double sr = 48000.0;
    const int64_t now = proc.totalSamples.load();
    // Notes spawn at the far edge, cross the hit line after ~1.2s/speed,
    // and keep scrolling past it, so they are visible on both sides.
    const float approach = vertical ? area.getHeight() * 0.60f
                                    : area.getWidth() * 0.60f;
    const float pxPerSec = approach * speed / 1.2f;
    constexpr int rollLow = 36, rollHigh = 84;
    auto pitchT = [&](int note) {
        return juce::jlimit(0.0f, 1.0f,
                            (note - rollLow) / (float) (rollHigh - rollLow));
    };

    // Deep-space backdrop with a soft vignette glow at the hit line.
    if (proc.apvts.getRawParameterValue("bgOn")->load() > 0.5f)
    {
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff0a0e24),
                                               area.getCentre().toFloat(),
                                               juce::Colour(0xff14161a),
                                               area.getBottomLeft().toFloat(), true));
        g.fillRect(area);
    }
    {
        bool autoCam = proc.apvts.getRawParameterValue("autoCam")->load() > 0.5f;
        float vizY = autoCam ? autoY
                             : proc.apvts.getRawParameterValue("vizY")->load();
        float vizZoom = autoCam ? autoZoom
                                : proc.apvts.getRawParameterValue("vizZoom")->load();
        auto centre = area.getCentre().toFloat();
        float offX = autoCam ? autoOffX * area.getWidth() * vizZoom : 0.0f;
        float offY = autoCam ? autoOffY * area.getHeight() * vizZoom
                             : vizY * area.getHeight() * 0.4f;
        g.addTransform(juce::AffineTransform::translation(-centre.x, -centre.y)
                           .scaled(vizZoom)
                           .translated(centre.x + offX, centre.y + offY));
    }
    const float hitPos = vertical ? area.getY() + area.getHeight() * 0.60f
                                  : area.getX() + area.getWidth() * 0.40f;
    const float tileW = juce::jlimit(44.0f, 110.0f, area.getWidth() * 0.11f);
    // Shockwave rings (kime explosions).
    for (auto it = rings.begin(); it != rings.end();)
    {
        it->radius += 7.0f;
        it->life -= 0.045f;
        if (it->life <= 0.0f) { it = rings.erase(it); continue; }
        g.setColour(it->colour.withAlpha(it->life * 0.8f));
        g.drawEllipse(it->x - it->radius, it->y - it->radius,
                      it->radius * 2.0f, it->radius * 2.0f, 3.0f);
        ++it;
    }

    // Particles.
    for (auto it = particles.begin(); it != particles.end();)
    {
        it->x += it->vx; it->y += it->vy;
        it->vy += 0.03f;
        it->life -= 0.03f;
        if (it->life <= 0.0f) { it = particles.erase(it); continue; }
        g.setColour(it->colour.withAlpha(it->life * 0.9f));
        g.fillEllipse(it->x - 2.0f, it->y - 2.0f, 4.0f, 4.0f);
        ++it;
    }

    const float tileH = tileW * 0.75f;
    juce::Random rng;

    for (auto it = vizNotes.begin(); it != vizNotes.end();)
    {
        auto& vn = it->second;
        double age = (now - vn.startSample) / sr;
        double dur = vn.endSample >= 0 ? (vn.endSample - vn.startSample) / sr
                                       : age;
        float head = (float) (age * pxPerSec);       // distance travelled
        float trailLen = (float) (dur * pxPerSec);
        float t = pitchT(vn.note);
        juce::Colour neon = juce::Colour::fromHSV(
            std::fmod(vn.note % 12 / 12.0f + 0.52f, 1.0f), 0.85f, 1.0f, 1.0f);

        float cx, cy;
        if (vertical) { cx = area.getX() + t * area.getWidth();
                        cy = hitPos - approach + head; }
        else          { cx = hitPos + approach - head;
                        cy = area.getBottom() - t * area.getHeight(); }

        bool past = vertical ? (cy - trailLen > area.getBottom() + tileH)
                             : (cx + trailLen < area.getX() - tileW);
        bool crossed = vertical ? (cy >= hitPos) : (cx <= hitPos);
        // Kime notes fly away after crossing: accelerate, drift, spin.
        float flyT = 0.0f;
        if (vn.kime && crossed)
        {
            flyT = (float) juce::jmax(0.0, age - 1.2 / speed);
            float boost = flyT * flyT * 420.0f;
            if (vertical) { cy += boost; cx += flyT * 90.0f; }
            else          { cx -= boost; cy -= flyT * 90.0f; }
        }
        if (past && vn.endSample >= 0) { it = vizNotes.erase(it); continue; }
        ++it;

        // The asset tile itself, with glow frame.
        float motionAmt = proc.apvts.getRawParameterValue("motion")->load();
        float kimeScale = (vn.kime ? 1.25f : 1.0f) * beatScale()
                          * (1.0f + motionAmt * 0.45f);
        auto r = juce::Rectangle<float>(tileW * kimeScale, tileH * kimeScale)
                     .withCentre({ cx, cy });
        if (vn.kime)
            drawKimeBurst(g, cx, cy, tileW * 0.85f, now / sr,
                              (vn.note % 2 == 0) ? 1.0f : -1.0f);
        const auto& asset = proc.assetFor(vn.assetIdx);
        if (! asset.frames.empty())
        {
            double pos = std::fmod(age, asset.duration);
            int frameIdx = asset.frameIndexAt(pos);
            bool cut = proc.apvts.getRawParameterValue("cutout")->load() > 0.5f
                   && frameIdx < (int) asset.cutFrames.size();
        auto img = cut ? asset.cutFrames[(size_t) frameIdx]
                       : asset.frames[(size_t) frameIdx];
            g.setOpacity(1.0f);
            if (vn.flip)
            {
                float sx = r.getWidth() / (float) img.getWidth();
                float sy = r.getHeight() / (float) img.getHeight();
                g.drawImageTransformed(img,
                    juce::AffineTransform::scale(-sx, sy)
                        .translated(r.getRight(), r.getY()));
            }
            else
            {
                g.drawImage(img, r, juce::RectanglePlacement::fillDestination);
            }
        }

        // Particle burst when the head crosses the hit line.
        if (crossed && ! vn.hitFired)
        {
            vn.hitFired = true;
            if (vn.kime)
                rings.push_back({ vertical ? cx : hitPos,
                                  vertical ? hitPos : cy, 6.0f, 1.0f,
                                  juce::Colour(0xffffd54f) });
            for (int i = 0; i < (vn.kime ? 70 : 0); ++i)
            {
                float ang = rng.nextFloat() * juce::MathConstants<float>::twoPi;
                float spd = (0.6f + rng.nextFloat() * 2.4f)
                            * (vn.kime ? 2.2f : 1.0f);
                particles.push_back({ vertical ? cx : hitPos,
                                      vertical ? hitPos : cy,
                                      std::cos(ang) * spd, std::sin(ang) * spd,
                                      1.0f, neon });
            }
        }
    }


}

void FAGakkiEditor::paintSpace(juce::Graphics& g, juce::Rectangle<int> area)
{
    // FPS view: notes fly from deep space toward the camera and past it.
    const float speed = proc.apvts.getRawParameterValue("vizSpeed")->load();
    const double sr = 48000.0;
    const int64_t now = proc.totalSamples.load();
    bool autoCam = proc.apvts.getRawParameterValue("autoCam")->load() > 0.5f;
    const float yaw = (autoCam ? autoYaw
                       : proc.apvts.getRawParameterValue("camYaw")->load()) * 0.9f;
    const float pitch = (autoCam ? autoPitch
                         : proc.apvts.getRawParameterValue("camPitch")->load()) * 0.9f;
    const float cx = area.getCentreX() - yaw * area.getWidth() * 0.35f;
    const float cy = area.getCentreY() + pitch * area.getHeight() * 0.35f;
    const float focal = area.getHeight() * 0.9f;
    const double crossTime = 1.6 / speed; // seconds from spawn to camera
    juce::Random rng;

    if (proc.apvts.getRawParameterValue("bgOn")->load() > 0.5f)
        g.fillAll(juce::Colour(0xff02030a));

    const bool bgOn = proc.apvts.getRawParameterValue("bgOn")->load() > 0.5f;
    // Warp starfield streaming past the camera.
    double tNow = now / sr;
    juce::Random starRng(12345);
    for (int i = 0; bgOn && i < 220; ++i)
    {
        float sx = starRng.nextFloat() * 2.0f - 1.0f;
        float sy = starRng.nextFloat() * 2.0f - 1.0f;
        float phase = starRng.nextFloat();
        float z = 1.0f - std::fmod(phase + (float) (tNow * 0.14 * speed), 1.0f);
        z = 0.04f + z * 0.96f;
        float px = cx + sx * focal / z * 0.55f;
        float py = cy + sy * focal / z * 0.55f;
        if (! area.contains((int) px, (int) py)) continue;
        float bright = juce::jlimit(0.0f, 1.0f, 1.1f - z);
        float len = (1.0f - z) * 26.0f;
        float dx = px - cx, dy = py - cy;
        float dl = std::sqrt(dx * dx + dy * dy) + 0.001f;
        g.setColour(juce::Colours::white.withAlpha(bright * 0.9f));
        g.drawLine(px, py, px + dx / dl * len, py + dy / dl * len,
                   0.6f + bright * 1.6f);
    }

    // Receding tunnel rings for depth.
    for (int i = 0; bgOn && i < 7; ++i)
    {
        float z = 0.18f + i * 0.16f
                  - std::fmod((float) (tNow * 0.14 * speed), 0.16f);
        float w = area.getWidth() * 0.62f / z * 0.35f;
        float h = area.getHeight() * 0.62f / z * 0.35f;
        g.setColour(juce::Colour(0xff2244aa).withAlpha(juce::jlimit(0.0f, 0.5f, 0.55f - z * 0.4f)));
        g.drawRoundedRectangle(juce::Rectangle<float>(w, h).withCentre({ cx, cy }),
                               18.0f, 1.2f);
    }

    for (auto it = rings.begin(); it != rings.end();)
    {
        it->radius += 8.0f;
        it->life -= 0.045f;
        if (it->life <= 0.0f) { it = rings.erase(it); continue; }
        g.setColour(it->colour.withAlpha(it->life * 0.8f));
        g.drawEllipse(it->x - it->radius, it->y - it->radius,
                      it->radius * 2.0f, it->radius * 2.0f, 3.0f);
        ++it;
    }
    for (auto it = particles.begin(); it != particles.end();)
    {
        it->x += it->vx; it->y += it->vy;
        it->vy += 0.03f;
        it->life -= 0.03f;
        if (it->life <= 0.0f) { it = particles.erase(it); continue; }
        g.setColour(it->colour.withAlpha(it->life * 0.9f));
        g.fillEllipse(it->x - 2.0f, it->y - 2.0f, 4.0f, 4.0f);
        ++it;
    }

    constexpr int rollLow = 36, rollHigh = 84;
    // Far notes first so near ones overlap correctly.
    std::vector<VizNote*> order;
    for (auto& [serial, vn] : vizNotes) order.push_back(&vn);
    std::sort(order.begin(), order.end(), [&](VizNote* a, VizNote* b) {
        return a->startSample < b->startSample;
    });

    for (auto* vnp : order)
    {
        auto& vn = *vnp;
        double age = (now - vn.startSample) / sr;
        double zNorm = age / crossTime; // 0 = at camera, 1 = far away
        if (zNorm > 1.15) continue;
        float z = 0.10f + (float) zNorm * 2.6f;
        float t = juce::jlimit(0.0f, 1.0f,
                               (vn.note - rollLow) / (float) (rollHigh - rollLow));
        float motionAmt = proc.apvts.getRawParameterValue("motion")->load();
        float wx = (t - 0.5f) * 1.15f
                   + std::sin((float) age * 5.0f + vn.note) * motionAmt * 0.30f;
        float wy = (0.5f - t) * 0.58f;
        if (vn.kime)
        {
            float flyT = (float) (zNorm * crossTime);
            wx += flyT * 0.35f;
            wy -= flyT * 0.35f;
        }
        // Orbit the camera around the scene (yaw/pitch rotation).
        float rx = wx * std::cos(yaw) + z * std::sin(yaw);
        float rz = -wx * std::sin(yaw) + z * std::cos(yaw);
        float ry = wy * std::cos(pitch) - rz * std::sin(pitch);
        rz = wy * std::sin(pitch) + rz * std::cos(pitch);
        if (rz < 0.05f) rz = 0.05f;
        float px = cx + rx * focal / rz * 0.42f;
        float py = cy + ry * focal / rz * 0.42f;
        float scale = juce::jmin(focal / z * 0.16f, area.getWidth() * 0.42f) * (vn.kime ? 1.25f : 1.0f);
        float tileW = scale * beatScale(), tileH = tileW * 0.75f;
        juce::Colour neon = juce::Colour::fromHSV(
            std::fmod(vn.note % 12 / 12.0f + 0.52f, 1.0f), 0.85f, 1.0f, 1.0f);
        float fade = juce::jlimit(0.0f, 1.0f, (float) zNorm / 0.06f)
                     * juce::jlimit(0.0f, 1.0f, (float) (1.15 - zNorm) / 0.35f);

        auto r = juce::Rectangle<float>(tileW, tileH).withCentre({ px, py });
        if (vn.kime)
            drawKimeBurst(g, px, py, tileW * 0.8f * fade, tNow,
                              (vn.note % 2 == 0) ? 1.0f : -1.0f);
        const auto& asset = proc.assetFor(vn.assetIdx);
        if (! asset.frames.empty() && fade > 0.02f)
        {
            double pos = std::fmod(age, asset.duration);
            int fIdx = asset.frameIndexAt(pos);
            bool cut = proc.apvts.getRawParameterValue("cutout")->load() > 0.5f
                       && fIdx < (int) asset.cutFrames.size();
            auto img = cut ? asset.cutFrames[(size_t) fIdx]
                           : asset.frames[(size_t) fIdx];
            g.setOpacity(fade);
            if (vn.flip)
            {
                float sx = r.getWidth() / (float) img.getWidth();
                float sy = r.getHeight() / (float) img.getHeight();
                g.drawImageTransformed(img,
                    juce::AffineTransform::scale(-sx, sy)
                        .translated(r.getRight(), r.getY()));
            }
            else
                g.drawImage(img, r, juce::RectanglePlacement::fillDestination);
            g.setOpacity(1.0f);
        }

        if (vn.kime && ! vn.hitFired
           )
        {
            vn.hitFired = true;
            rings.push_back({ px, py, 8.0f, 1.0f, juce::Colour(0xffffd54f) });
            for (int i = 0; i < 46; ++i)
            {
                float ang = rng.nextFloat() * juce::MathConstants<float>::twoPi;
                float spd = (0.6f + rng.nextFloat() * 2.4f) * 2.2f;
                particles.push_back({ px, py, std::cos(ang) * spd,
                                      std::sin(ang) * spd, 1.0f,
                                      juce::Colour(0xffffd54f) });
            }
        }
    }


}
