// Offline render test: play root, root+12, root+7, root, root+5 retriggered, write WAV.
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include <iostream>

int main(int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI init;
    FAGakkiProcessor proc;
    const double sr = 48000.0;
    const int block = 512;
    for (int i = 1; i < argc; ++i)
    {
        juce::String arg(argv[i]);
        auto setParam = [&proc](const char* id, float v) {
            if (auto* prm = proc.apvts.getParameter(id))
                prm->setValueNotifyingHost(prm->convertTo0to1(v));
        };
        if (arg == "--reverse") setParam("reverseMode", 2.0f);
        else if (arg == "--rootlock") setParam("rootLock", 1.0f);
        else if (arg == "--drive") setParam("drive", 0.8f);
        else if (arg == "--delay") setParam("delayMix", 0.5f);
    }
    proc.prepareToPlay(sr, block);
    const int root = proc.assets[0].rootNote;
    std::cout << "asset: " << proc.assets[0].frames.size() << " frames, "
              << proc.assets[0].duration << "s, root " << root
              << " cents " << proc.assets[0].rootCents
              << ", latency " << proc.getLatencySamples() << "\n";

    // notes: (startSec, note, durSec)
    std::vector<std::tuple<double,int,double>> notes = {
        {0.0, root, 0.9}, {1.0, root + 12, 0.9}, {2.0, root + 7, 0.9},
        {3.0, root, 0.4}, {3.5, root + 5, 0.9}
    };
    double totalSec = 5.0;
    if (argc > 2 && juce::String(argv[2]).startsWithChar('-') == false)
    {
        notes.clear();
        double lastEnd = 0;
        for (auto& line : juce::StringArray::fromLines(
                 juce::File(argv[2]).loadFileAsString()))
        {
            auto t = juce::StringArray::fromTokens(line.trim(), " \t", "");
            t.removeEmptyStrings();
            if (t.size() < 3) continue;
            double st = t[0].getDoubleValue(), du = t[2].getDoubleValue();
            notes.emplace_back(st, t[1].getIntValue(), du);
            lastEnd = juce::jmax(lastEnd, st + du);
        }
        totalSec = lastEnd + 1.0;
    }
    const int total = (int) (sr * totalSec);
    juce::AudioBuffer<float> out(2, total);
    out.clear();

    for (int pos = 0; pos < total; pos += block)
    {
        int n = juce::jmin(block, total - pos);
        juce::AudioBuffer<float> buf(2, n);
        juce::MidiBuffer midi;
        for (auto& [start, note, dur] : notes)
        {
            int onAt = (int) (start * sr) - pos;
            int offAt = (int) ((start + dur) * sr) - pos;
            if (onAt >= 0 && onAt < n)
                midi.addEvent(juce::MidiMessage::noteOn(1, note, (juce::uint8) 110), onAt);
            if (offAt >= 0 && offAt < n)
                midi.addEvent(juce::MidiMessage::noteOff(1, note), offAt);
        }
        proc.processBlock(buf, midi);
        for (int ch = 0; ch < 2; ++ch)
            out.copyFrom(ch, pos, buf, ch, 0, n);
    }

    juce::String path = argc > 1 ? argv[1] : "mad-test.wav";
    juce::File file(path);
    file.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer(
        wav.createWriterFor(new juce::FileOutputStream(file), sr, 2, 16, {}, 0));
    if (writer) writer->writeFromAudioSampleBuffer(out, 0, total);

    for (int sec = 0; sec < (int) totalSec; ++sec)
    {
        double sum = 0;
        for (int i = sec * (int) sr; i < (sec + 1) * (int) sr; ++i)
        {
            float s = out.getSample(0, i);
            sum += s * s;
        }
        std::cout << "sec " << sec << " RMS " << std::sqrt(sum / sr) << "\n";
    }
    std::cout << "wrote " << path << "\n";
    return 0;
}
