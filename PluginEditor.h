#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace ui
{
    const juce::Colour accent { 0xff6366f1 }, ink { 0xff17171b }, grey { 0xff85858f },
                       paper { 0xfff6f6f8 }, line { 0xffdedee4 }, screen { 0xff0e0e12 };
    inline juce::Font font (float size, bool bold = false)
    {
        return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
    }
}

class BlantoLook : public juce::LookAndFeel_V4
{
public:
    BlantoLook();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
};

class Waveform : public juce::Component
{
public:
    void push (const Slice&);
    void paint (juce::Graphics&) override;
private:
    static constexpr int size = 300;
    Slice history[size];
    int head = 0;
};

class LoudEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LoudEditor (LoudProcessor&);
    ~LoudEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void showAdvanced (bool);

private:
    void timerCallback() override;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;

    LoudProcessor& proc;
    BlantoLook look;
    Waveform wave;
    juce::Slider loud, mix, input, ceiling, output;
    juce::ToggleButton on { "On" }, match { "Level Match" };
    juce::TextButton edge[3], prev { "<" }, next { ">" }, advanced { "Advanced +" };
    std::unique_ptr<juce::ParameterAttachment> edgeAttachment;
    std::unique_ptr<SA> loudA, mixA, inputA, ceilingA, outputA;
    std::unique_ptr<BA> onA, matchA;
    bool open = false;
    int shavedHold = 0, shownProgram = -1;
};
