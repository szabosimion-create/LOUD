#pragma once
#include <deque>
#include "Plugin.h"
#include "Theme.h"

namespace ui
{
    struct Look : juce::LookAndFeel_V4
    {
        Look() { apply(); }

        void apply()
        {
            auto& t = theme();
            const auto panel = t.c[Theme::panel], text = t.c[Theme::text], line = t.line();
            setColour (juce::ComboBox::backgroundColourId, panel);
            setColour (juce::ComboBox::outlineColourId, line);
            setColour (juce::ComboBox::textColourId, text);
            setColour (juce::ComboBox::arrowColourId, text);
            setColour (juce::PopupMenu::backgroundColourId, panel);
            setColour (juce::PopupMenu::textColourId, text);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, line);
            setColour (juce::PopupMenu::highlightedTextColourId, text);
            setColour (juce::Slider::thumbColourId, t.c[Theme::accentB]);
            setColour (juce::Slider::trackColourId, t.c[Theme::accentA]);
            setColour (juce::Slider::backgroundColourId, line);
            setColour (juce::TextEditor::textColourId, text);
            setColour (juce::TextEditor::backgroundColourId, panel);
            setColour (juce::Label::textColourId, text);
        }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                               float start, float end, juce::Slider& s) override
        {
            auto& t = theme();
            auto r = juce::Rectangle<int> (x, y, w, h).toFloat();
            const float ring = t.a[Theme::ringWidth];
            const float rad = juce::jmin (r.getWidth(), r.getHeight()) / 2.f - 12.f;
            const auto c = r.getCentre();
            const float angle = start + pos * (end - start);
            auto arc = [&] (float to)
            {
                juce::Path p; p.addCentredArc (c.x, c.y, rad, rad, 0.f, start, to, true);
                return p;
            };
            const juce::PathStrokeType stroke (ring, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
            g.setColour (t.line());
            g.strokePath (arc (end), stroke);
            if (pos > 0.001f)
            {
                juce::Path lit; stroke.createStrokedPath (lit, arc (angle));
                shadow (g, lit, t.glowColour().withAlpha (juce::jmin (1.f, 0.8f * t.a[Theme::glow])), 9);
                g.setGradientFill (t.across ({ c.x - rad, c.y, rad * 2, 1.f }));
                g.fillPath (lit);
            }
            const float inner = rad - ring / 2.f - 7.f;
            juce::Path cap; cap.addEllipse (c.x - inner, c.y - inner, inner * 2, inner * 2);
            const auto face = t.knob == 2 ? juce::Colour (0xff1b1d22) : t.c[Theme::panel];
            const auto ink = t.knob == 2 ? juce::Colour (0xfff2f3f5) : t.c[Theme::text];
            if (t.knob != 1)
            {
                shadow (g, cap, juce::Colours::black.withAlpha (juce::jmin (1.f, 0.18f * t.a[Theme::shadowAmount])), 14, 6);
                g.setGradientFill ({ face.brighter (0.05f), c.x, c.y - inner, face.darker (0.07f), c.x, c.y + inner, false });
                g.fillPath (cap);
                g.setColour (face.brighter (0.25f));
                g.drawEllipse (c.x - inner + 1, c.y - inner + 1, inner * 2 - 2, inner * 2 - 2, 1.5f);
            }
            const juce::Point<float> dot (c.x + (inner - 8.f) * std::sin (angle), c.y - (inner - 8.f) * std::cos (angle));
            g.setColour (ink);
            g.fillEllipse (dot.x - 3.f, dot.y - 3.f, 6.f, 6.f);
            g.setFont (font (juce::jmax (12.f, rad * 0.46f), true));
            g.drawText (juce::String (juce::roundToInt (s.getValue())), r, juce::Justification::centred);
        }

        void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool) override
        {
            auto& t = theme();
            const auto r = b.getLocalBounds().toFloat().reduced (2.f);
            juce::Path p; p.addRoundedRectangle (r, t.radius (r.getHeight()));
            if (b.getToggleState())
            {
                shadow (g, p, t.glowColour().withAlpha (juce::jmin (1.f, 0.7f * t.a[Theme::glow])), 6);
                g.setGradientFill (t.across (r));
            }
            else
                g.setColour (over ? t.line() : t.c[Theme::panel]);
            g.fillPath (p);
        }

        void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
        {
            g.setColour (b.getToggleState() ? theme().onAccent() : theme().c[Theme::text]);
            g.setFont (font (13.f, true));
            g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
        }

        void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) override
        {
            auto& t = theme();
            const auto r = juce::Rectangle<int> (w, h).toFloat().reduced (1.f);
            g.setColour (t.c[Theme::panel]); g.fillRoundedRectangle (r, t.radius (r.getHeight()));
            g.setColour (t.line());          g.drawRoundedRectangle (r, t.radius (r.getHeight()), 1.f);
            juce::Path v; v.startNewSubPath (w - 22.f, h * 0.43f); v.lineTo (w - 17.f, h * 0.6f); v.lineTo (w - 12.f, h * 0.43f);
            g.setColour (t.c[Theme::text]); g.strokePath (v, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    };
}

class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (BlantoTune&);
    ~Editor() override { setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;
    void resized() override;
    void push (float sung, float tuned);
    void setAdvanced (bool open);
    void refresh() { timerCallback(); }
    void showSettings (bool open) { setSettings (open); }
    void showMyThemes() { setSettings (true); panel.showLibrary (true); }

private:
    void timerCallback() override;
    void set (const char* id, float value);
    void applyPreset (int);

    BlantoTune& plugin;
    ui::Look look;
    juce::Slider tune, human, mix, vibrato, flex, formant;
    juce::TextButton advanced { "Advanced" };
    std::array<juce::TextButton, 5> voices;
    juce::TextButton settings { "Settings" };
    ui::SettingsPanel panel;
    int themeVersion = -1;
    void setSettings (bool open);
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> vibratoA, flexA, formantA;
    juce::ComboBox preset;
    juce::TextButton on { "ON" };
    std::array<juce::TextButton, 12> keys;
    std::array<juce::TextButton, 3> scales;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tuneA, humanA, mixA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onA;
    std::deque<std::pair<float, float>> history;
    float centre = 62.f;
    juce::Rectangle<int> graph;
};
