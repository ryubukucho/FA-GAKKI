#include "PluginProcessor.h"
#include "PluginEditor.h"

FAGakkiProcessor::FAGakkiProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createLayout())
{
    for (int i = 0; i < maxVoices; ++i)
    {
        voiceNote[i].store(-1);
        voicePos[i].store(0.0);
        voiceSerial[i].store(0);
        voiceFlip[i].store(false);
        voiceReverse[i].store(false);
        voiceKime[i].store(false);
        voiceVel[i].store(0.0f);
        voiceAssetIdx[i].store(0);
    }
    assets.emplace_back();
    assets[0].load();
    if (auto* p = apvts.getParameter("fineCents"))
        p->setValueNotifyingHost(p->convertTo0to1((float) assets[0].rootCents));
}

juce::AudioProcessorValueTreeState::ParameterLayout
FAGakkiProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "assetChoice", 1 }, "Asset", assetNames(), 0));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "assetRandom", 1 }, "Asset Random", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "rootLock", 1 }, "Root Lock", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "fineCents", 1 }, "Fine (cents)",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 1.0f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "loop", 1 }, "Loop", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "release", 1 }, "Release (ms)",
        juce::NormalisableRange<float>(5.0f, 1000.0f, 1.0f, 0.4f), 80.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "gain", 1 }, "Gain",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "flipMode", 1 }, "Flip",
        juce::StringArray { "Off", "Alternate", "Always" }, 1));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "reverseMode", 1 }, "Reverse",
        juce::StringArray { "Off", "Video", "Audio+Video" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "motion", 1 }, "Motion",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.85f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "hpf", 1 }, "HPF (Hz)",
        juce::NormalisableRange<float>(20.0f, 2000.0f, 1.0f, 0.35f), 20.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "lpf", 1 }, "LPF (Hz)",
        juce::NormalisableRange<float>(200.0f, 20000.0f, 1.0f, 0.35f), 20000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "drive", 1 }, "Drive",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "displayMode", 1 }, "Display",
        juce::StringArray { "Tiles", "Visualizer", "3D Space" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "scrollDir", 1 }, "Scroll",
        juce::StringArray { "Vertical", "Horizontal" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "vizSpeed", 1 }, "Viz Speed",
        juce::NormalisableRange<float>(0.2f, 3.0f, 0.01f), 1.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "camYaw", 1 }, "Cam Yaw",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.01f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "camPitch", 1 }, "Cam Pitch",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.01f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "vizY", 1 }, "Viz Y",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.01f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "vizZoom", 1 }, "Viz Zoom",
        juce::NormalisableRange<float>(0.5f, 2.5f, 0.01f), 1.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "autoCam", 1 }, "Auto Cam", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "bgOn", 1 }, "Background", true));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { "bgColor", 1 }, "BG Color",
        juce::StringArray { "Blue", "Green", "Magenta", "Black", "White",
                            "Yellow" }, 0));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { "cutout", 1 }, "Cutout", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "beatFx", 1 }, "Beat FX",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "fxFreq", 1 }, "FX Freq",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "delayMix", 1 }, "Delay Mix",
        juce::NormalisableRange<float>(0.0f, 0.8f, 0.01f), 0.0f));
    return { params.begin(), params.end() };
}

bool FAGakkiProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void FAGakkiProcessor::prepareToPlay(double sr, int)
{
    sampleRate = sr;
    for (auto& v : voices)
        v.prepare(sr, &assets[0]);
    setLatencySamples(voices[0].latency);
    for (int ch = 0; ch < 2; ++ch)
    {
        hpState[ch] = hpPrevIn[ch] = lpState[ch] = 0.0f;
        delayBuf[ch].assign((size_t) (sr * 2.0), 0.0f);
    }
    delayPos = 0;
}

void FAGakkiProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                            juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const int numSamples = buffer.getNumSamples();

    const bool rootLock = apvts.getRawParameterValue("rootLock")->load() > 0.5f;
    const float fineSemitones =
        apvts.getRawParameterValue("fineCents")->load() * 0.01f;
    const bool loop = apvts.getRawParameterValue("loop")->load() > 0.5f;
    const float releaseMs = apvts.getRawParameterValue("release")->load();
    const float gainDb = apvts.getRawParameterValue("gain")->load();
    const int flipMode = (int) apvts.getRawParameterValue("flipMode")->load();
    const int reverseMode = (int) apvts.getRawParameterValue("reverseMode")->load();

    int pos = 0;
    auto renderUpTo = [&](int end)
    {
        if (end > pos)
        {
            for (auto& v : voices)
                v.render(buffer, pos, end - pos);
            pos = end;
        }
    };

    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        renderUpTo(juce::jlimit(0, numSamples, meta.samplePosition));

        if (msg.isNoteOn())
        {
            // Polyphonic: reuse the same-note voice, else a free voice,
            // else steal the oldest.
            int idx = -1;
            for (int i = 0; i < maxVoices; ++i)
                if (voices[i].active && voices[i].note == msg.getNoteNumber())
                    idx = i;
            if (idx < 0)
                for (int i = 0; i < maxVoices; ++i)
                    if (! voices[i].active) { idx = i; break; }
            if (idx < 0)
            {
                idx = 0;
                for (int i = 1; i < maxVoices; ++i)
                    if (voices[i].serial < voices[idx].serial)
                        idx = i;
            }
            bool flip = false;
            if (flipMode == 1) { flip = flipState; flipState = ! flipState; }
            else if (flipMode == 2) flip = true;
            int assetIdx = (int) apvts.getRawParameterValue("assetChoice")->load();
            if (apvts.getRawParameterValue("assetRandom")->load() > 0.5f
                && assets.size() > 1)
                assetIdx = rng.nextInt((int) assets.size());
            voices[idx].asset = &assetFor(assetIdx);
            voices[idx].assetIdx = assetIdx;
            const float effRoot = rootLock ? (float) msg.getNoteNumber()
                : (float) assetFor(assetIdx).rootNote + fineSemitones;
            voices[idx].trigger(msg.getNoteNumber(),
                                msg.getFloatVelocity(),
                                effRoot, loop, 3.0f,
                                flip, reverseMode >= 1, reverseMode >= 2);
            voices[idx].serial = nextSerial++;
            // Kime (accent / phrase-peak) detection: loud, after a gap,
            // big leap, or on a downbeat.
            {
                double gapSec = lastNoteOnSample >= 0
                    ? (sampleCounter - lastNoteOnSample) / sampleRate : 1.0;
                int leap = lastNoteNumber >= 0
                    ? std::abs(msg.getNoteNumber() - lastNoteNumber) : 0;
                int score = 0;
                if (msg.getFloatVelocity() >= 0.92f) ++score;
                if (gapSec >= 0.6) ++score;
                if (leap >= 9) ++score;
                if (auto* ph = getPlayHead())
                    if (auto posInfo = ph->getPosition())
                        if (auto ppq = posInfo->getPpqPosition())
                        {
                            double frac = *ppq - std::floor(*ppq);
                            if (frac < 0.06 || frac > 0.94) ++score;
                        }
                float fxFreq = apvts.getRawParameterValue("fxFreq")->load();
                int needed = fxFreq < 0.33f ? 3 : (fxFreq < 0.75f ? 2 : 1);
                voices[idx].kime = fxFreq > 0.01f
                    && (score >= needed || msg.getFloatVelocity() >= 0.98f);
                lastNoteOnSample = sampleCounter;
                lastNoteNumber = msg.getNoteNumber();
            }
            pushEvent(msg.getNoteNumber(), 1, voices[idx].serial,
                      msg.getFloatVelocity(), flip, voices[idx].kime,
                      assetIdx);
            currentNote.store(msg.getNoteNumber());
        }
        else if (msg.isController())
        {
            static const char* ccParams[] = {
                "fineCents", "release", "gain", "hpf", "lpf",
                "drive", "delayMix", "motion", "fxFreq", "beatFx" };
            int cc = msg.getControllerNumber();
            if (cc >= 20 && cc <= 29)
                if (auto* param = apvts.getParameter(ccParams[cc - 20]))
                    param->setValueNotifyingHost(
                        msg.getControllerValue() / 127.0f);
        }
        else if (msg.isNoteOff())
        {
            for (auto& v : voices)
                if (v.active && v.note == msg.getNoteNumber() && ! v.releasing)
                {
                    v.release(releaseMs);
                    pushEvent(v.note, 0, v.serial, 0.0f, v.flip);
                }
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            for (auto& v : voices) v.release(releaseMs);
            currentNote.store(-1);
        }
    }
    renderUpTo(numSamples);
    sampleCounter += numSamples;
    totalSamples.store(sampleCounter);

    // ---- Master EQ / drive / delay ----
    {
        const float hpfHz = apvts.getRawParameterValue("hpf")->load();
        const float lpfHz = apvts.getRawParameterValue("lpf")->load();
        const float drive = apvts.getRawParameterValue("drive")->load();
        const float delayMix = apvts.getRawParameterValue("delayMix")->load();
        const float hpA = (float) std::exp(-2.0 * juce::MathConstants<double>::pi
                                           * hpfHz / sampleRate);
        const float lpA = 1.0f - (float) std::exp(-2.0 * juce::MathConstants<double>::pi
                                                   * lpfHz / sampleRate);
        double bpm = 120.0;
        if (auto* ph = getPlayHead())
            if (auto posInfo = ph->getPosition())
            {
                if (auto b = posInfo->getBpm()) bpm = *b;
                hostBpm.store(bpm);
                if (auto ppq = posInfo->getPpqPosition())
                    hostPpq.store(*ppq);
                hostPlaying.store(posInfo->getIsPlaying());
            }
        const int delaySamples = juce::jlimit(1, (int) delayBuf[0].size() - 1,
            (int) (sampleRate * 60.0 / bpm * 0.75)); // dotted eighth
        const int nCh = juce::jmin(2, buffer.getNumChannels());
        for (int i = 0; i < numSamples; ++i)
        {
            for (int ch = 0; ch < nCh; ++ch)
            {
                float x = buffer.getSample(ch, i);
                // one-pole high-pass then low-pass
                float hp = hpA * (hpState[ch] + x - hpPrevIn[ch]);
                hpPrevIn[ch] = x;
                hpState[ch] = hp;
                lpState[ch] += lpA * (hp - lpState[ch]);
                x = lpState[ch];
                if (drive > 0.001f)
                {
                    float sat = std::tanh(x * (1.0f + drive * 8.0f))
                                / (1.0f + drive * 2.0f);
                    x = x + (sat - x) * juce::jmin(1.0f, drive * 1.5f);
                    if (drive > 0.5f) // bit-crush in the top half
                    {
                        float steps = std::pow(2.0f, 16.0f - (drive - 0.5f) * 24.0f);
                        float crushed = std::round(x * steps) / steps;
                        x = x + (crushed - x) * (drive - 0.5f) * 2.0f;
                    }
                }
                if (delayMix > 0.001f)
                {
                    auto& db = delayBuf[ch];
                    int readPos = delayPos - delaySamples;
                    if (readPos < 0) readPos += (int) db.size();
                    float wet = db[(size_t) readPos];
                    db[(size_t) delayPos] = x + wet * 0.35f;
                    x += wet * delayMix;
                }
                buffer.setSample(ch, i, x);
            }
            if (++delayPos >= (int) delayBuf[0].size()) delayPos = 0;
        }
    }
    buffer.applyGain(juce::Decibels::decibelsToGain(gainDb));

    bool anyActive = false;
    int latestNote = -1;
    uint64_t latestSerial = 0;
    for (int i = 0; i < maxVoices; ++i)
    {
        auto& v = voices[i];
        voiceNote[i].store(v.active ? v.note : -1);
        voicePos[i].store(v.active ? v.positionSeconds() : 0.0);
        voiceSerial[i].store(v.serial);
        voiceFlip[i].store(v.active && v.flip);
        voiceReverse[i].store(v.active && v.reverseVideo);
        voiceKime[i].store(v.active && v.kime);
        voiceAssetIdx[i].store(v.assetIdx);
        voiceVel[i].store(v.active ? v.velocityGain : 0.0f);
        if (v.active)
        {
            anyActive = true;
            if (v.serial >= latestSerial)
            {
                latestSerial = v.serial;
                latestNote = v.note;
                playheadSeconds.store(v.positionSeconds());
            }
        }
    }
    playing.store(anyActive);
    currentNote.store(latestNote);
}

void FAGakkiProcessor::pushEvent(int note, int kind, uint64_t serial,
                                 float vel, bool flip, bool kime, int assetIdx)
{
    int idx = eventWrite.load() % maxEvents;
    auto& e = events[idx];
    e.note.store(note);
    e.kind.store(kind);
    e.serial.store(serial);
    e.atSample.store(sampleCounter);
    e.vel.store(vel);
    e.flip.store(flip);
    e.kime.store(kime);
    e.assetIdx.store(assetIdx);
    eventWrite.store(eventWrite.load() + 1);
}

void FAGakkiProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary(*xml, destData);
}

void FAGakkiProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* FAGakkiProcessor::createEditor()
{
    return new FAGakkiEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new FAGakkiProcessor();
}
