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
    }
    asset.load();
    if (auto* p = apvts.getParameter("rootNote"))
        p->setValueNotifyingHost(p->convertTo0to1((float) asset.rootNote));
    if (auto* p = apvts.getParameter("fineCents"))
        p->setValueNotifyingHost(p->convertTo0to1((float) asset.rootCents));
}

juce::AudioProcessorValueTreeState::ParameterLayout
FAGakkiProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID { "rootNote", 1 }, "Root Note", 24, 96, 57));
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
        v.prepare(sr, &asset);
    setLatencySamples(voices[0].latency);
}

void FAGakkiProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                            juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    const int numSamples = buffer.getNumSamples();

    const float rootSemitones = apvts.getRawParameterValue("rootNote")->load()
        + apvts.getRawParameterValue("fineCents")->load() * 0.01f;
    const bool loop = apvts.getRawParameterValue("loop")->load() > 0.5f;
    const float releaseMs = apvts.getRawParameterValue("release")->load();
    const float gainDb = apvts.getRawParameterValue("gain")->load();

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
            voices[idx].trigger(msg.getNoteNumber(),
                                msg.getFloatVelocity(),
                                rootSemitones, loop, 3.0f);
            voices[idx].serial = nextSerial++;
            currentNote.store(msg.getNoteNumber());
        }
        else if (msg.isNoteOff())
        {
            for (auto& v : voices)
                if (v.active && v.note == msg.getNoteNumber() && ! v.releasing)
                    v.release(releaseMs);
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            for (auto& v : voices) v.release(releaseMs);
            currentNote.store(-1);
        }
    }
    renderUpTo(numSamples);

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
