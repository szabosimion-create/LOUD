#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "TuneEngine.h"

class BlantoTune : public juce::AudioProcessor
{
public:
    BlantoTune();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Blanto Tune"; }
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

    juce::AudioProcessorValueTreeState params;
    std::atomic<float> sung { 0.f }, tuned { 0.f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    TuneEngine engine;
    std::vector<float> dryDelay[2];
    int delayPos = 0;
};
