#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <SoundTouch.h>
#include "Asset.h"

// One monophonic playback voice: pitch-shifted (constant speed) asset playback
// via SoundTouch. Retriggering restarts from the beginning.
struct Voice
{
    soundtouch::SoundTouch st;
    const Asset* asset = nullptr;
    double hostRate = 48000.0;

    bool active = false;
    bool releasing = false;
    int note = -1;
    float velocityGain = 1.0f;
    float env = 0.0f;              // current envelope level
    float envTarget = 0.0f;
    float envCoeff = 0.0f;         // per-sample smoothing towards target

    double srcPos = 0.0;           // next source position to feed (source samples)
    int64_t outPos = 0;            // output samples produced since trigger
    bool srcExhausted = false;
    bool loop = false;
    bool flip = false;             // editor: draw mirrored
    bool reverseVideo = false;     // editor: frame index runs backwards
    bool reverseAudio = false;     // feed source backwards
    bool kime = false;             // accent / phrase-peak note
    int assetIdx = 0;
    uint64_t serial = 0;           // trigger order (for stealing / display)
    int latency = 0;               // SoundTouch initial latency (samples)

    std::vector<float> inBuf, outBuf;

    void prepare(double sampleRate, const Asset* a)
    {
        hostRate = sampleRate;
        asset = a;
        inBuf.assign(16384 * 2, 0.0f);
        outBuf.assign(16384 * 2, 0.0f);
        resetSt();
    }

    void resetSt()
    {
        st.clear();
        st.setSampleRate((uint) hostRate);
        st.setChannels(2);
        st.setTempo(1.0f);
        st.setRate(1.0f);
        st.setPitchSemiTones(0.0f);
        st.setSetting(SETTING_USE_QUICKSEEK, 0);
        st.setSetting(SETTING_SEQUENCE_MS, 25);
        st.setSetting(SETTING_SEEKWINDOW_MS, 10);
        st.setSetting(SETTING_OVERLAP_MS, 6);
        st.setSetting(SETTING_USE_AA_FILTER, 1);
        latency = st.getSetting(SETTING_INITIAL_LATENCY);
    }

    void trigger(int midiNote, float velocity, float rootSemitones, bool shouldLoop, float attackMs,
                 bool flipFlag = false, bool revVideo = false, bool revAudio = false)
    {
        resetSt();
        st.setPitchSemiTones((float) midiNote - rootSemitones);
        note = midiNote;
        velocityGain = velocity;
        loop = shouldLoop;
        flip = flipFlag;
        reverseVideo = revVideo;
        reverseAudio = revAudio;
        srcPos = 0;
        outPos = 0;
        srcExhausted = false;
        active = true;
        releasing = false;
        env = 0.0f;
        envTarget = 1.0f;
        envCoeff = coeffFor(attackMs);
        feed(16384); // prime the pitch shifter
    }

    void release(float releaseMs)
    {
        if (! active) return;
        releasing = true;
        envTarget = 0.0f;
        envCoeff = coeffFor(releaseMs);
    }

    void kill() { active = false; env = 0.0f; }

    float coeffFor(float ms) const
    {
        double samples = juce::jmax(1.0, ms * 0.001 * hostRate);
        return (float) (1.0 - std::exp(-1.0 / samples));
    }

    // Feed up to n source frames (resampled to host rate by simple linear interp
    // on the fly; asset is 48k and hosts are usually 44.1/48/96k).
    void feed(int n)
    {
        if (asset == nullptr || srcExhausted) return;
        const auto& src = asset->audio;
        const int srcLen = src.getNumSamples();
        const double ratio = asset->assetSampleRate / hostRate;
        int fed = 0;
        while (fed < n)
        {
            if (srcPos >= srcLen)
            {
                if (loop) srcPos = std::fmod(srcPos, (double) srcLen);
                else { srcExhausted = true; st.flush(); break; }
            }
            int chunk = juce::jmin(n - fed, 8192);
            for (int i = 0; i < chunk; ++i)
            {
                double p = srcPos + i * ratio;
                if (loop) p = std::fmod(p, (double) srcLen);
                if (reverseAudio) p = (double) (srcLen - 1) - p;
                int i0 = juce::jlimit(0, srcLen - 2, (int) p);
                float frac = juce::jlimit(0.0f, 1.0f, (float) (p - i0));
                int i1 = (i0 + 1) % srcLen;
                inBuf[(size_t) (fed + i) * 2 + 0] =
                    src.getSample(0, i0) * (1 - frac) + src.getSample(0, i1) * frac;
                inBuf[(size_t) (fed + i) * 2 + 1] =
                    src.getSample(1, i0) * (1 - frac) + src.getSample(1, i1) * frac;
            }
            st.putSamples(inBuf.data() + (size_t) fed * 2, (uint) chunk);
            srcPos += chunk * ratio;
            fed += chunk;
        }
    }

    // Render numSamples into buffer (additive). Returns false when finished.
    bool render(juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
    {
        if (! active) return false;
        int done = 0;
        while (done < numSamples)
        {
            int want = juce::jmin(numSamples - done, 8192);
            uint got = st.receiveSamples(outBuf.data(), (uint) want);
            if (got == 0)
            {
                if (srcExhausted) { kill(); break; }
                feed(8192);
                got = st.receiveSamples(outBuf.data(), (uint) want);
                if (got == 0)
                {
                    if (srcExhausted) { kill(); break; }
                    // still buffering: output silence for the rest of this block
                    break;
                }
            }
            for (uint i = 0; i < got; ++i)
            {
                env += (envTarget - env) * envCoeff;
                float g = env * velocityGain;
                buffer.addSample(0, startSample + done + (int) i, outBuf[i * 2 + 0] * g);
                if (buffer.getNumChannels() > 1)
                    buffer.addSample(1, startSample + done + (int) i, outBuf[i * 2 + 1] * g);
            }
            done += (int) got;
            outPos += got;
            if (! srcExhausted && st.numSamples() < 8192)
                feed(8192);
        }
        if (releasing && env < 0.0005f)
            kill();
        return active;
    }

    // Source-timeline position in seconds (for video sync), latency-compensated.
    double positionSeconds() const
    {
        int64_t p = juce::jmax<int64_t>(0, outPos - latency);
        return (double) p / hostRate;
    }
};
