#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Asset.h"
#include "Voice.h"

class FAGakkiProcessor : public juce::AudioProcessor
{
public:
    FAGakkiProcessor();
    ~FAGakkiProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "FA-gakki"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    Asset asset;

    // For the editor (written on audio thread, read on message thread)
    std::atomic<double> playheadSeconds { 0.0 };
    std::atomic<bool> playing { false };
    std::atomic<int> currentNote { -1 };

    static constexpr int maxVoices = 8;
    std::atomic<int> voiceNote[maxVoices];
    std::atomic<double> voicePos[maxVoices];
    std::atomic<uint64_t> voiceSerial[maxVoices];
    std::atomic<bool> voiceFlip[maxVoices];
    std::atomic<bool> voiceReverse[maxVoices];
    std::atomic<float> voiceVel[maxVoices];

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    Voice voices[maxVoices];
    uint64_t nextSerial = 1;
    bool flipState = false;

    // Master EQ / drive / delay state
    float hpState[2] = {}, hpPrevIn[2] = {}, lpState[2] = {};
    std::vector<float> delayBuf[2];
    int delayPos = 0;
    double sampleRate = 48000.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FAGakkiProcessor)
};
