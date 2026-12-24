#pragma once
#include "PluginProcessor.h"

class QuebertuneLookAndFeel : public juce::LookAndFeel_V4
{
public:
    QuebertuneLookAndFeel();
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
};

// Rotary slider with an eased progress arc and its value printed underneath.
class Knob : public juce::Slider
{
public:
    Knob (const juce::String& title, const juce::String& unit);
    void paint (juce::Graphics&) override;
    void animate();
private:
    juce::String title, unit;
    float shown = 0.0f, glow = 0.0f;
};

class Keyboard : public juce::Component
{
public:
    explicit Keyboard (QuebertuneAudioProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void animate();
private:
    juce::Rectangle<float> keyBounds (int midi) const;
    static bool isBlack (int midi);
    static constexpr int low = 36, high = 76; // C2 to E5
    QuebertuneAudioProcessor& processor;
    std::array<float, high - low + 1> enabled {}, lit {};
};

// Everything is laid out on a fixed 1536 x 976 canvas, which the editor scales to fit.
class Canvas : public juce::Component
{
public:
    explicit Canvas (QuebertuneAudioProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void animate();
private:
    void paintBackground (juce::Graphics&);

    QuebertuneAudioProcessor& processor;
    Knob retune { "RETUNE SPEED", "ms" }, amount { "AMOUNT", "%" }, humanize { "HUMANIZE", "%" }, formant { "FORMANT", "%" };
    juce::ComboBox keyBox, scaleBox;
    juce::TextButton latencyButton;
    Keyboard keyboard;
    juce::Image background;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> retuneLink, amountLink, humanizeLink, formantLink;
    std::unique_ptr<juce::ParameterAttachment> keyLink, scaleLink, latencyLink;

    bool lowRequested = true;
    float phase = 0.0f, latencyGlow = 1.0f, meterPosition = 0.5f, meterLevel = 0.0f, flash = 0.0f;
    int note = -1;
};

class QuebertuneAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit QuebertuneAudioProcessorEditor (QuebertuneAudioProcessor&);
    ~QuebertuneAudioProcessorEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
    void resized() override;
private:
    void timerCallback() override { canvas.animate(); }
    QuebertuneLookAndFeel lookAndFeel;
    Canvas canvas;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (QuebertuneAudioProcessorEditor)
};
