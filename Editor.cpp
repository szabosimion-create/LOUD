#include "Editor.h"

static const char* noteNames[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };

Editor::Editor (BlantoTune& p) : AudioProcessorEditor (p), plugin (p)
{
    setLookAndFeel (&look);
    for (auto* s : { &tune, &human, &mix })
    {
        s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible (s);
    }
    tuneA  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.params, "tune", tune);
    humanA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.params, "human", human);
    mixA   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.params, "mix", mix);
    on.setClickingTogglesState (true);
    onA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.params, "on", on);
    addAndMakeVisible (on);

    preset.addItemList ({ "Natural", "Pop", "Hard Tune", "Gentle Fix" }, 1);
    preset.setTextWhenNothingSelected ("Presets");
    preset.onChange = [this] { applyPreset (preset.getSelectedItemIndex()); };
    addAndMakeVisible (preset);

    for (int i = 0; i < 12; ++i)
    {
        keys[(size_t) i].setButtonText (noteNames[i]);
        keys[(size_t) i].onClick = [this, i] { set ("key", (float) i); };
        addAndMakeVisible (keys[(size_t) i]);
    }
    const char* scaleNames[3] = { "Major", "Minor", "Any" };
    for (int i = 0; i < 3; ++i)
    {
        scales[(size_t) i].setButtonText (scaleNames[i]);
        scales[(size_t) i].onClick = [this, i] { set ("scale", (float) i); };
        addAndMakeVisible (scales[(size_t) i]);
    }
    for (auto* s : { &vibrato, &flex, &formant })
    {
        s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        addChildComponent (s);
    }
    vibratoA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.params, "vibrato", vibrato);
    flexA    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.params, "flex", flex);
    formantA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.params, "formant", formant);
    const char* voiceNames[5] = { "Auto", "Low Male", "Male", "Female", "Soprano" };
    for (int i = 0; i < 5; ++i)
    {
        voices[(size_t) i].setButtonText (voiceNames[i]);
        voices[(size_t) i].onClick = [this, i] { set ("voice", (float) i); };
        addChildComponent (voices[(size_t) i]);
    }
    settings.onClick = [this] { setSettings (! panel.isVisible()); };
    addAndMakeVisible (settings);
    panel.onChange = [this] { look.apply(); sendLookAndFeelChange(); repaint(); };
    addChildComponent (panel);
    advanced.onClick = [this] { setAdvanced (! vibrato.isVisible()); };
    addAndMakeVisible (advanced);
    setSize (640, 480);
    timerCallback();
    startTimerHz (30);
}

void Editor::set (const char* id, float value)
{
    auto* p = plugin.params.getParameter (id);
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 (value));
    p->endChangeGesture();
}

void Editor::applyPreset (int i)
{
    static const float v[4][2] = { { 30, 60 }, { 65, 35 }, { 100, 0 }, { 10, 80 } };
    if (i >= 0 && i < 4) { set ("tune", v[i][0]); set ("human", v[i][1]); }
}

void Editor::push (float sung, float tuned)
{
    history.emplace_back (sung, tuned);
    if (history.size() > 150) history.pop_front();
    if (sung > 0) centre += (sung - centre) * 0.05f;
    repaint (graph);
}

void Editor::timerCallback()
{
    const int key = (int) plugin.params.getRawParameterValue ("key")->load();
    const int scale = (int) plugin.params.getRawParameterValue ("scale")->load();
    for (int i = 0; i < 12; ++i) keys[(size_t) i].setToggleState (i == key, juce::dontSendNotification);
    for (int i = 0; i < 3; ++i) scales[(size_t) i].setToggleState (i == scale, juce::dontSendNotification);
    const int voice = (int) plugin.params.getRawParameterValue ("voice")->load();
    for (int i = 0; i < 5; ++i) voices[(size_t) i].setToggleState (i == voice, juce::dontSendNotification);
    if (themeVersion != ui::theme().version)   // another instance may have changed it
    {
        themeVersion = ui::theme().version;
        look.apply(); sendLookAndFeelChange(); repaint();
    }
    push (plugin.sung.load(), plugin.tuned.load());
}

void Editor::paint (juce::Graphics& g)
{
    auto& t = ui::theme();
    using T = ui::Theme;
    const auto cBg = t.c[T::bg], cPanel = t.c[T::panel], cText = t.c[T::text], cDim = t.c[T::dim];
    const float shade = t.a[T::shadowAmount];
    auto black = [shade] (float a) { return juce::Colours::black.withAlpha (juce::jmin (1.f, a * shade)); };
    g.fillAll (cBg);
    g.setFont (ui::font (20.f, true));
    g.setColour (cText); g.drawText ("BLANTO", 20, 12, 90, 30, juce::Justification::centredLeft);
    g.setGradientFill (t.across ({ 108.f, 16.f, 62.f, 22.f })); g.fillRoundedRectangle (108.f, 16.f, 62.f, 22.f, t.radius (22.f));
    g.setColour (t.onAccent()); g.setFont (ui::font (14.f, true));
    g.drawText ("TUNE", 108, 16, 62, 22, juce::Justification::centred);

    juce::Path screen; screen.addRoundedRectangle (graph.toFloat(), t.radius (44.f));
    ui::shadow (g, screen, black (0.18f), 18, 6);
    g.setColour (t.c[T::screen]);
    g.fillPath (screen);
    // pill-shaped tracks behind the key and scale buttons
    for (auto r : { juce::Rectangle<float> (56.f, 230.f, 380.f, 32.f), juce::Rectangle<float> (442.f, 230.f, 180.f, 32.f) })
    {
        juce::Path p; p.addRoundedRectangle (r, t.radius (32.f));
        ui::shadow (g, p, black (0.08f), 8, 2);
        g.setColour (cPanel); g.fillPath (p);
    }
    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (screen);
        const float semi = (float) graph.getHeight() / 12.f;
        auto yFor = [&] (float midi) { return (float) graph.getCentreY() - (midi - centre) * semi; };
        g.setFont (ui::font (11.f));
        for (int m = (int) centre - 7; m <= (int) centre + 7; ++m)
        {
            if (yFor ((float) m) < (float) graph.getY() + 14 || yFor ((float) m) > (float) graph.getBottom() - 14) continue;
            g.setColour (t.c[T::grid]);
            if (juce::String (noteNames[((m % 12) + 12) % 12]).length() > 1) continue;   // natural notes only
            g.drawHorizontalLine ((int) yFor ((float) m), (float) graph.getX() + 38, (float) graph.getRight() - 8);
            g.setColour (cDim);
            g.drawText (juce::String (noteNames[((m % 12) + 12) % 12]) + juce::String (m / 12 - 1),
                        graph.getX() + 14, (int) yFor ((float) m) - 7, 30, 14, juce::Justification::centredLeft);
        }
        const float step = (float) (graph.getWidth() - 48) / 149.f;
        for (int pass : { 1, 0 })   // sung goes on top so it stays visible
        {
            juce::Path path; bool drawing = false;
            const float x0 = (float) graph.getRight() - 8 - step * (float) (history.size() - 1);
            for (size_t i = 0; i < history.size(); ++i)
            {
                float v = pass == 0 ? history[i].first : history[i].second;
                if (v > 0)
                {
                    float sum = 0; int count = 0;
                    for (size_t j = i > 0 ? i - 1 : 0; j <= i + 1 && j < history.size(); ++j)
                    {
                        const float o = pass == 0 ? history[j].first : history[j].second;
                        if (o > 0 && std::abs (o - v) < 1.f) { sum += o; ++count; }
                    }
                    v = sum / (float) count;
                }
                if (v <= 0) { drawing = false; continue; }
                if (i > 0 && std::abs (v - (pass == 0 ? history[i - 1].first : history[i - 1].second)) > 1.5f) drawing = false;
                const float x = x0 + step * (float) i;
                if (drawing) path.lineTo (x, yFor (v)); else path.startNewSubPath (x, yFor (v));
                drawing = true;
            }
            if (pass == 0) g.setColour (t.c[T::sung]);
            else           g.setGradientFill (t.across ({ (float) graph.getX(), (float) graph.getY(), (float) graph.getWidth(), 1.f }));
            const juce::PathStrokeType stroke (pass == 0 ? juce::jmax (1.f, t.a[T::lineWidth] * 0.6f) : t.a[T::lineWidth], juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
            const auto soft = path.createPathWithRoundedCorners (16.f);
            if (pass == 1 && ! soft.isEmpty())
            {
                juce::Path lit; stroke.createStrokedPath (lit, soft);
                ui::shadow (g, lit, t.glowColour().withAlpha (juce::jmin (1.f, 0.9f * t.a[T::glow])), 9);
            }
            g.strokePath (soft, stroke);
        }
        const float now = history.empty() ? 0.f : history.back().second;
        const int m = juce::roundToInt (now);
        g.setColour (t.c[T::screen].contrasting (0.9f)); g.setFont (ui::font (13.f, true));
        g.drawText (now > 0 ? juce::String (noteNames[m % 12]) + juce::String (m / 12 - 1) : "-",
                    graph.getRight() - 66, graph.getY() + 10, 48, 18, juce::Justification::centredRight);
        g.setFont (ui::font (12.f));
        g.setColour (t.c[T::sung]); g.fillEllipse ((float) graph.getX() + 46, (float) graph.getY() + 16, 7.f, 7.f);
        g.setColour (t.glowColour()); g.fillEllipse ((float) graph.getX() + 100, (float) graph.getY() + 16, 7.f, 7.f);
        g.setColour (t.c[T::sung]);  g.drawText ("Sung", graph.getX() + 57, graph.getY() + 10, 40, 18, juce::Justification::centredLeft);
        g.setColour (t.glowColour()); g.drawText ("Tuned", graph.getX() + 111, graph.getY() + 10, 50, 18, juce::Justification::centredLeft);
    }

    g.setColour (cDim); g.setFont (ui::font (12.f, true));
    g.drawText ("KEY", 20, 232, 40, 28, juce::Justification::centredLeft);
    auto label = [&] (const juce::Slider& s, const char* name, const char* hint)
    {
        auto r = s.getBounds();
        g.setColour (cText); g.setFont (ui::font (14.f, true));
        g.drawText (name, r.getX() - 30, r.getBottom(), r.getWidth() + 60, 18, juce::Justification::centred);
        g.setColour (cDim); g.setFont (ui::font (11.f));
        g.drawText (hint, r.getX() - 30, r.getBottom() + 17, r.getWidth() + 60, 16, juce::Justification::centred);
    };
    label (tune, "TUNE", "Natural - Robotic");
    label (human, "HUMAN", "Exact - Loose");
    label (mix, "MIX", "Dry - Wet");

    if (vibrato.isVisible())
    {
        juce::Path card; card.addRoundedRectangle (20.f, 484.f, 600.f, 196.f, t.radius (44.f));
        ui::shadow (g, card, black (0.10f), 16, 5);
        g.setColour (cPanel); g.fillPath (card);
        g.setColour (cDim); g.setFont (ui::font (12.f, true));
        g.drawText ("VOICE", 36, 498, 60, 30, juce::Justification::centredLeft);
        g.setColour (cBg); g.fillRoundedRectangle (100.f, 497.f, 504.f, 32.f, t.radius (32.f));
        label (vibrato, "VIBRATO", "Flat - Natural - Wide");
        label (flex, "FLEX", "Strict - Free");
        label (formant, "FORMANT", "Deeper - Brighter");
    }
}

void Editor::resized()
{
    preset.setBounds (250, 13, 150, 28);
    on.setBounds (562, 13, 58, 28);
    settings.setBounds (470, 13, 86, 28);
    panel.setBounds (0, 480, 640, 320);
    graph = { 20, 52, 600, 168 };
    advanced.setBounds (510, 444, 112, 28);
    for (int i = 0; i < 5; ++i) voices[(size_t) i].setBounds (102 + i * 100, 499, 100, 28);
    vibrato.setBounds (96, 536, 104, 104);
    flex.setBounds    (268, 536, 104, 104);
    formant.setBounds (440, 536, 104, 104);
    for (int i = 0; i < 12; ++i) keys[(size_t) i].setBounds (60 + i * 31, 232, 30, 28);
    for (int i = 0; i < 3; ++i) scales[(size_t) i].setBounds (446 + i * 58, 232, 57, 28);
    tune.setBounds  (84, 268, 136, 136);
    human.setBounds (264, 268, 136, 136);
    mix.setBounds   (442, 276, 120, 120);
}

void Editor::setAdvanced (bool open)
{
    if (open) { panel.setVisible (false); settings.setToggleState (false, juce::dontSendNotification); }
    for (auto* s : { &vibrato, &flex, &formant }) s->setVisible (open);
    for (auto& v : voices) v.setVisible (open);
    advanced.setToggleState (open, juce::dontSendNotification);
    advanced.setButtonText (open ? "Close" : "Advanced");
    setSize (640, open ? 696 : 480);
    repaint();
}

void Editor::setSettings (bool open)
{
    if (open) setAdvanced (false);
    panel.setVisible (open);
    panel.sync();
    settings.setToggleState (open, juce::dontSendNotification);
    setSize (640, open ? 812 : 480);
    repaint();
}
