#include "PluginProcessor.h"
#include "PluginEditor.h"

using APF = juce::AudioParameterFloat;

juce::AudioProcessorValueTreeState::ParameterLayout LoudProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto add = [&l] (const char* id, const char* name, float lo, float hi, float step, float def)
    {
        l.add (std::make_unique<APF> (juce::ParameterID { id, 1 }, name,
                                      juce::NormalisableRange<float> (lo, hi, step), def));
    };
    add ("loud", "Loud", 0, 100, 1, 25);
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "edge", 1 }, "Edge",
                                                         juce::StringArray { "Soft", "Firm", "Hard" }, 1));
    add ("mix", "Mix", 0, 100, 1, 100);
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "on", 1 }, "On", true));
    add ("input", "Input", -12, 12, 0.1f, 0);
    add ("ceiling", "Ceiling", -12, 0, 0.1f, -0.3f);
    add ("output", "Output", -12, 12, 0.1f, 0);
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "match", 1 }, "Level Match", false));
    return l;
}

LoudProcessor::LoudProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "BlantoLoud", layout())
{
    auto raw = [this] (const char* id) { return state.getRawParameterValue (id); };
    pLoud = raw ("loud");   pEdge = raw ("edge");       pMix = raw ("mix");       pOn = raw ("on");
    pInput = raw ("input"); pCeiling = raw ("ceiling"); pOutput = raw ("output"); pMatch = raw ("match");
}

bool LoudProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto out = b.getMainOutputChannelSet();
    return out == b.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void LoudProcessor::prepareToPlay (double sampleRate, int expectedBlock)
{
    const auto channels = (juce::uint32) juce::jmax (1, getTotalNumOutputChannels());
    maxBlock = juce::jmax (1, expectedBlock);

    // 4x túlmintavételezés: a vágás felharmonikusai ne tükröződjenek vissza
    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        channels, 2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    oversampling->initProcessing ((size_t) maxBlock);
    const int latency = juce::roundToInt (oversampling->getLatencyInSamples());
    setLatencySamples (latency);

    dryDelay.prepare ({ sampleRate, (juce::uint32) maxBlock, channels });
    dryDelay.setDelay ((float) latency);
    dry.setSize ((int) channels, maxBlock);

    for (auto* s : { &drive, &ceil, &knee, &outGain }) s->reset (sampleRate * 4.0, 0.03);
    for (auto* s : { &mix, &onAmount }) s->reset (sampleRate, 0.02);
    sliceLength = juce::jmax (1, (int) (sampleRate / 90.0));
    reset();
}

void LoudProcessor::reset()
{
    if (oversampling != nullptr) oversampling->reset();
    dryDelay.reset();
    drive.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pInput->load() + blanto::driveDbForLoud (*pLoud)));
    ceil.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pCeiling->load()));
    knee.setCurrentAndTargetValue (blanto::kneeForEdge ((int) *pEdge));
    mix.setCurrentAndTargetValue (*pMix * 0.01f);
    onAmount.setCurrentAndTargetValue (*pOn > 0.5f ? 1.0f : 0.0f);
    outGain.setCurrentAndTargetValue (1.0f);
    sliceCount = 0;
    current = {};
}

void LoudProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)         { process (b, false); }
void LoudProcessor::processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer&) { process (b, true); }

void LoudProcessor::process (juce::AudioBuffer<float>& buffer, bool forceBypass)
{
    juce::ScopedNoDenormals noDenormals;
    if (oversampling == nullptr) return;
    juce::dsp::AudioBlock<float> whole (buffer);
    auto used = whole.getSubsetChannelBlock (0, (size_t) juce::jmin (buffer.getNumChannels(), dry.getNumChannels()));

    // egyes hostok a megígértnél nagyobb blokkot adnak
    for (size_t pos = 0; pos < used.getNumSamples(); pos += (size_t) maxBlock)
        processChunk (used.getSubBlock (pos, juce::jmin ((size_t) maxBlock, used.getNumSamples() - pos)), forceBypass);
}

void LoudProcessor::processChunk (juce::dsp::AudioBlock<float> block, bool forceBypass)
{
    const int channels = (int) block.getNumChannels(), n = (int) block.getNumSamples();

    // késleltetett eredeti jel (Mix, On, hullámforma)
    for (int c = 0; c < channels; ++c)
        for (int i = 0; i < n; ++i)
        {
            dryDelay.pushSample (c, block.getSample (c, i));
            dry.setSample (c, i, dryDelay.popSample (c));
        }

    const float inDb = *pInput, loudDb = blanto::driveDbForLoud (*pLoud), outDb = *pOutput;
    drive.setTargetValue (juce::Decibels::decibelsToGain (inDb + loudDb));
    ceil.setTargetValue (juce::Decibels::decibelsToGain (pCeiling->load()));
    knee.setTargetValue (blanto::kneeForEdge ((int) *pEdge));
    // Level Match: a hozzáadott erősítést visszaveszi, így csak a hangszín hallatszik
    outGain.setTargetValue (juce::Decibels::decibelsToGain (outDb - (*pMatch > 0.5f ? inDb + loudDb : 0.0f)));
    mix.setTargetValue (*pMix * 0.01f);
    onAmount.setTargetValue (*pOn > 0.5f && ! forceBypass ? 1.0f : 0.0f);

    auto up = oversampling->processSamplesUp (block);
    bool shavedNow = false;
    for (size_t i = 0; i < up.getNumSamples(); ++i)
    {
        const float g = drive.getNextValue(), c = ceil.getNextValue(),
                    k = knee.getNextValue(), o = outGain.getNextValue();
        for (size_t ch = 0; ch < up.getNumChannels(); ++ch)
        {
            auto* d = up.getChannelPointer (ch);
            const float x = d[i] * g;
            const float y = blanto::shave (x, c, k);
            if (std::abs (x) - std::abs (y) > 0.06f * std::abs (x)) shavedNow = true; // kb. 0.5 dB felett
            d[i] = y * o;
        }
    }
    oversampling->processSamplesDown (block);

    for (int i = 0; i < n; ++i)
    {
        const float m = mix.getNextValue(), on = onAmount.getNextValue();
        // a visszamintavételező szűrő kicsit túllőhet: a plafon itt is érvényes
        const float limit = juce::Decibels::decibelsToGain (pCeiling->load()
                              + juce::jmax (0.0f, outDb));
        float before = 0, after = 0;
        for (int c = 0; c < channels; ++c)
        {
            const float d = dry.getSample (c, i);
            const float w = juce::jlimit (-limit, limit, block.getSample (c, i));
            const float y = d + on * m * (w - d);
            block.setSample (c, i, y);
            before = juce::jmax (before, std::abs (d));
            after  = juce::jmax (after, std::abs (y));
        }
        current.before = juce::jmax (current.before, before);
        current.after  = juce::jmax (current.after, after);
        current.shaved = current.shaved || (shavedNow && on > 0.5f);

        if (++sliceCount >= sliceLength)
        {
            const auto scope = fifo.write (1);
            if (scope.blockSize1 > 0) slices[scope.startIndex1] = current;
            current = {};
            sliceCount = 0;
        }
    }
}

void LoudProcessor::setCurrentProgram (int i)
{
    program = juce::jlimit (0, numPresets - 1, i);
    const auto& p = presets[program];
    auto set = [this] (const char* id, float v)
    {
        auto* param = state.getParameter (id);
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (v));
        param->endChangeGesture();
    };
    set ("loud", p.loud); set ("edge", (float) p.edge); set ("mix", p.mix); set ("ceiling", p.ceiling);
    state.state.setProperty ("program", program, nullptr);
}

void LoudProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = state.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void LoudProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType()))
        {
            state.replaceState (juce::ValueTree::fromXml (*xml));
            program = juce::jlimit (0, numPresets - 1, (int) state.state.getProperty ("program", 0));
        }
}

juce::AudioProcessorEditor* LoudProcessor::createEditor() { return new LoudEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LoudProcessor(); }
