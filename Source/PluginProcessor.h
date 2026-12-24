#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "DSP/PitchDetector.h"
#include "DSP/PitchCorrector.h"
#include "DSP/PitchShifter.h"

class QuebertuneAudioProcessor : public juce::AudioProcessor, private juce::AsyncUpdater
{
public:
    QuebertuneAudioProcessor();
    ~QuebertuneAudioProcessor() override { cancelPendingUpdate(); }

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Quebertune Pro"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Allowed pitch classes: the key/scale, with the user's keyboard toggles applied.
    int activeNoteMask() const;

    juce::AudioProcessorValueTreeState apvts;

    // Written by the audio thread, read by the editor.
    std::atomic<float> detectedMidi { -1.0f };
    std::atomic<int> targetNote { -1 };
    std::atomic<bool> activeLowLatency { true };
    std::atomic<float> activeLatencyMs { 14.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void applyMode (bool lowLatency);
    void handleAsyncUpdate() override { setLatencySamples (latencySamples.load()); }

    std::atomic<float>* key; std::atomic<float>* scale; std::atomic<float>* retune; std::atomic<float>* amount;
    std::atomic<float>* humanize; std::atomic<float>* formant; std::atomic<float>* lowLatency;
    std::array<std::atomic<float>*, 12> toggles {};

    PitchDetector detector;
    PitchCorrector corrector;
    std::array<PitchShifter, 2> shifters;
    std::atomic<int> latencySamples { 0 };
    double sr = 44100.0, period = 220.0, ratio = 1.0;
    bool voiced = false;
    int sinceEstimate = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (QuebertuneAudioProcessor)
};
