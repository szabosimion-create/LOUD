#include "Plugin.h"
#include "Editor.h"

juce::AudioProcessorValueTreeState::ParameterLayout BlantoTune::layout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "key", 1 }, "Key",
             StringArray { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "scale", 1 }, "Scale", StringArray { "Major","Minor","Any" }, 2));
    auto knob = [&] (const char* id, const char* name, float def)
    { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.f, 100.f, 1.f), def)); };
    knob ("tune", "Tune", 30.f);
    knob ("human", "Human", 50.f);
    knob ("mix", "Mix", 100.f);
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "voice", 1 }, "Voice",
             StringArray { "Auto", "Low Male", "Male", "Female", "Soprano" }, 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "vibrato", 1 }, "Vibrato", NormalisableRange<float> (0.f, 200.f, 1.f), 100.f));
    knob ("flex", "Flex", 0.f);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "formant", 1 }, "Formant", NormalisableRange<float> (-100.f, 100.f, 1.f), 0.f));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "on", 1 }, "On", true));
    return l;
}

BlantoTune::BlantoTune()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "state", layout()) {}

void BlantoTune::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    setLatencySamples (engine.getLatency());
    for (auto& d : dryDelay) d.assign ((size_t) engine.getLatency(), 0.f);
    delayPos = 0;
}

bool BlantoTune::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == l.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

// Vocals are treated as one mono source: the tuned signal goes to every channel.
void BlantoTune::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin (2, buffer.getNumChannels());
    if (channels == 0 || dryDelay[0].empty()) return;

    TuneEngine::Settings s;
    s.key   = (int) params.getRawParameterValue ("key")->load();
    s.scale = (int) params.getRawParameterValue ("scale")->load();
    s.tune  = params.getRawParameterValue ("tune")->load() / 100.f;
    s.human = params.getRawParameterValue ("human")->load() / 100.f;
    s.voice   = (int) params.getRawParameterValue ("voice")->load();
    s.vibrato = params.getRawParameterValue ("vibrato")->load() / 100.f;
    s.flex    = params.getRawParameterValue ("flex")->load() / 100.f;
    s.formant = params.getRawParameterValue ("formant")->load() * 0.04f;
    const bool on = params.getRawParameterValue ("on")->load() > 0.5f;
    const float mix = on ? params.getRawParameterValue ("mix")->load() / 100.f : 0.f;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float mono = 0.f;
        for (int c = 0; c < channels; ++c) mono += buffer.getSample (c, i);
        float unused;
        const float wet = engine.process (mono / (float) channels, s, unused);

        for (int c = 0; c < channels; ++c)
        {
            const float dry = dryDelay[c][(size_t) delayPos];
            dryDelay[c][(size_t) delayPos] = buffer.getSample (c, i);
            buffer.setSample (c, i, dry + mix * (wet - dry));
        }
        delayPos = (delayPos + 1) % (int) dryDelay[0].size();
    }
    sung = engine.getSung();
    tuned = engine.getTuned();
}

void BlantoTune::getStateInformation (juce::MemoryBlock& data)
{
    if (auto xml = params.copyState().createXml()) copyXmlToBinary (*xml, data);
}

void BlantoTune::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (params.state.getType())) params.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* BlantoTune::createEditor() { return new Editor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BlantoTune(); }
