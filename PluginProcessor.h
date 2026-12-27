#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Clipper.h"

struct Preset { const char* name; float loud; int edge; float mix, ceiling; };

inline const Preset presets[] = {
    { "Default",        25, 1, 100, -0.3f }, { "Gentle Lift",   15, 0, 100, -0.3f },
    { "Warm Verse",     30, 0, 100, -0.5f }, { "Soft Hook",     40, 0, 100, -0.3f },
    { "Pop Lead",       45, 1, 100, -0.3f }, { "Rap Upfront",   55, 1, 100, -0.3f },
    { "Trap Hard",      65, 2, 100, -0.3f }, { "Adlib Push",    60, 1,  85, -1.0f },
    { "Doubles",        35, 0,  80, -1.0f }, { "Parallel Heat", 80, 2,  45, -0.3f },
    { "Whisper Up",     70, 0, 100, -1.0f }, { "Podcast",       35, 1, 100, -1.0f },
    { "Stream Safe",    30, 1, 100, -1.5f }, { "Max Loud",      90, 2, 100, -0.3f } };
inline constexpr int numPresets = (int) (sizeof (presets) / sizeof (presets[0]));

// Egy oszlop a hullámformán
struct Slice { float before = 0, after = 0; bool shaved = false; };

class LoudProcessor : public juce::AudioProcessor
{
public:
    LoudProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Blanto Loud"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return numPresets; }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int i) override { return presets[juce::jlimit (0, numPresets - 1, i)].name; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState state;

    // hang szál -> felület, zár nélkül
    juce::AbstractFifo fifo { 512 };
    Slice slices[512];

    int editorWidthAdvanced = 0; // 1, ha az Advanced nyitva volt

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void process (juce::AudioBuffer<float>&, bool forceBypass);
    void processChunk (juce::dsp::AudioBlock<float>, bool forceBypass);

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay { 4096 };
    juce::AudioBuffer<float> dry;
    juce::SmoothedValue<float> drive, ceil, knee, mix, onAmount, outGain;
    int maxBlock = 0, sliceLength = 512, sliceCount = 0, program = 0;
    Slice current;

    std::atomic<float> *pLoud, *pEdge, *pMix, *pOn, *pInput, *pCeiling, *pOutput, *pMatch;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LoudProcessor)
};
