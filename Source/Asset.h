#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "BinaryData.h"

// Embedded asset pack (asset.zip): meta.json + audio.wav + frameXXXX.jpg
struct Asset
{
    juce::AudioBuffer<float> audio;      // stereo, assetSampleRate
    double assetSampleRate = 48000.0;
    std::vector<juce::Image> frames;
    std::vector<juce::Image> cutFrames; // person cutout (alpha PNG)
    double fps = 30.0;
    double duration = 0.0;               // seconds
    int rootNote = 57;
    double rootCents = 0.0;   // source pitch offset from rootNote

    bool load()
    {
        auto stream = std::make_unique<juce::MemoryInputStream>(
            BinaryData::asset_zip, (size_t) BinaryData::asset_zipSize, false);
        juce::ZipFile zip(stream.release(), true);

        for (int i = 0; i < zip.getNumEntries(); ++i)
        {
            auto* entry = zip.getEntry(i);
            if (entry == nullptr) continue;
            std::unique_ptr<juce::InputStream> in(zip.createStreamForEntry(i));
            if (in == nullptr) continue;

            if (entry->filename == "meta.json")
            {
                auto meta = juce::JSON::parse(in->readEntireStreamAsString());
                fps = (double) meta.getProperty("fps", 30.0);
                duration = (double) meta.getProperty("duration", 0.0);
                rootNote = (int) meta.getProperty("rootNote", 57);
                rootCents = (double) meta.getProperty("rootCents", 0.0);
                assetSampleRate = (double) meta.getProperty("sampleRate", 48000.0);
            }
            else if (entry->filename == "audio.wav")
            {
                juce::WavAudioFormat wav;
                std::unique_ptr<juce::AudioFormatReader> reader(
                    wav.createReaderFor(in.release(), true));
                if (reader != nullptr)
                {
                    audio.setSize((int) reader->numChannels, (int) reader->lengthInSamples);
                    reader->read(&audio, 0, (int) reader->lengthInSamples, 0, true, true);
                    if (audio.getNumChannels() == 1)
                    {
                        juce::AudioBuffer<float> stereo(2, audio.getNumSamples());
                        stereo.copyFrom(0, 0, audio, 0, 0, audio.getNumSamples());
                        stereo.copyFrom(1, 0, audio, 0, 0, audio.getNumSamples());
                        audio = std::move(stereo);
                    }
                }
            }
            else if (entry->filename.startsWith("cut") && entry->filename.endsWith(".png"))
            {
                auto img = juce::ImageFileFormat::loadFrom(*in);
                if (img.isValid())
                    cutFrames.push_back(img);
            }
            else if (entry->filename.startsWith("frame") && entry->filename.endsWith(".jpg"))
            {
                auto img = juce::ImageFileFormat::loadFrom(*in);
                if (img.isValid())
                    frames.push_back(img);
            }
        }
        // Zip entry order is creation order (frame0000, frame0001, ...),
        // which make_pack.py guarantees.
        return audio.getNumSamples() > 0 && ! frames.empty();
    }

    int frameIndexAt(double seconds) const
    {
        if (frames.empty()) return -1;
        double t = duration > 0 ? std::fmod(seconds, duration) : seconds;
        if (t < 0) t += duration;
        int idx = (int) std::floor(t * fps);
        return juce::jlimit(0, (int) frames.size() - 1, idx);
    }
};
