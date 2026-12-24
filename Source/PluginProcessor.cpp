#include "PluginProcessor.h"
#include "PluginEditor.h"

QuebertuneAudioProcessor::QuebertuneAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    auto raw = [this] (const juce::String& id) { return apvts.getRawParameterValue (id); };
    key = raw ("key");           scale = raw ("scale");     retune = raw ("retune");
    amount = raw ("amount");     humanize = raw ("humanize"); formant = raw ("formant");
    lowLatency = raw ("lowLatency");
    for (int i = 0; i < 12; ++i) toggles[(size_t) i] = raw ("toggle" + juce::String (i));
}

juce::AudioProcessorValueTreeState::ParameterLayout QuebertuneAudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    StringArray keys, scales;
    for (auto* n : ScaleMapper::noteNames) keys.add (n);
    for (auto* n : ScaleMapper::scaleNames) scales.add (n);

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Key", keys, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Scale", scales, 0));

    auto knob = [&] (const char* id, const char* name, NormalisableRange<float> range, float def)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def));
    };
    knob ("retune", "Retune Speed", { 0.0f, 400.0f, 1.0f, 0.4f }, 20.0f);
    knob ("amount", "Amount", { 0.0f, 100.0f, 1.0f }, 100.0f);
    knob ("humanize", "Humanize", { 0.0f, 100.0f, 1.0f }, 50.0f);
    knob ("formant", "Formant", { 0.0f, 100.0f, 1.0f }, 100.0f);

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "lowLatency", 1 }, "Low Latency", true));
    for (int i = 0; i < 12; ++i)
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { "toggle" + String (i), 1 },
                                                          "Toggle " + String (ScaleMapper::noteNames[i]), false));
    return layout;
}

int QuebertuneAudioProcessor::activeNoteMask() const
{
    int mask = ScaleMapper::mask ((int) key->load(), (int) scale->load());
    for (int i = 0; i < 12; ++i)
        if (toggles[(size_t) i]->load() > 0.5f) mask ^= 1 << i;
    return mask;
}

void QuebertuneAudioProcessor::applyMode (bool low)
{
    const double seconds = low ? 0.014 : 0.024;
    latencySamples = (int) std::lround (sr * seconds);
    for (auto& s : shifters) { s.reset(); s.setLatency (latencySamples.load()); }
    corrector.reset();
    activeLowLatency = low;
    activeLatencyMs = (float) (seconds * 1000.0);
    period = sr * 0.005;
    ratio = 1.0;
    voiced = false;
}

void QuebertuneAudioProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    detector.prepare (sr);
    for (auto& s : shifters) s.prepare (sr);
    applyMode (lowLatency->load() > 0.5f);
    setLatencySamples (latencySamples.load());
    sinceEstimate = 0;
}

bool QuebertuneAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == l.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void QuebertuneAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const bool low = lowLatency->load() > 0.5f;
    if (low != activeLowLatency.load())
    {
        applyMode (low);
        triggerAsyncUpdate(); // report the new latency from the message thread
    }

    const int channels = juce::jmin (2, buffer.getNumChannels());
    const int mask = activeNoteMask();
    const float minHz = low ? 80.0f : 60.0f; // longest period must fit inside the latency

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float mono = 0.0f;
        for (int c = 0; c < channels; ++c) mono += buffer.getSample (c, i);
        ++sinceEstimate;

        if (detector.push (mono / (float) juce::jmax (1, channels), minHz))
        {
            const float hz = detector.frequency();
            const float semis = corrector.process (hz, mask, retune->load(), amount->load() * 0.01f,
                                                   humanize->load() * 0.01f, (float) (sinceEstimate / sr));
            sinceEstimate = 0;
            voiced = hz >= minHz;
            period = voiced ? sr / hz : sr * 0.005;
            ratio = voiced ? juce::jlimit (0.7, 1.4, std::pow (2.0, semis / 12.0)) : 1.0;
            detectedMidi = hz > 0.0f ? 69.0f + 12.0f * std::log2 (hz / 440.0f) : -1.0f;
            targetNote = corrector.targetNote();
        }

        for (int c = 0; c < channels; ++c)
            buffer.setSample (c, i, shifters[(size_t) c].process (buffer.getSample (c, i), period, voiced,
                                                                  ratio, formant->load() * 0.01));
    }
}

void QuebertuneAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void QuebertuneAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* QuebertuneAudioProcessor::createEditor() { return new QuebertuneAudioProcessorEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new QuebertuneAudioProcessor(); }
