#include "PluginEditor.h"

using namespace ui;

BlantoLook::BlantoLook()
{
    setColour (juce::Slider::textBoxTextColourId, ink);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, ink);
    setColour (juce::TooltipWindow::backgroundColourId, ink);
    setColour (juce::TooltipWindow::textColourId, juce::Colours::white);
}

void BlantoLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                   float a0, float a1, juce::Slider& s)
{
    auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float d = juce::jmin (area.getWidth(), area.getHeight());
    auto box = area.withSizeKeepingCentre (d, d).reduced (d * 0.07f);
    const auto c = box.getCentre();
    const float r = box.getWidth() * 0.5f, angle = a0 + pos * (a1 - a0), th = juce::jmax (2.5f, d * 0.035f);

    juce::Path track, value;
    track.addCentredArc (c.x, c.y, r, r, 0, a0, a1, true);
    g.setColour (line);
    g.strokePath (track, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (pos > 0.001f)
    {
        value.addCentredArc (c.x, c.y, r, r, 0, a0, angle, true);
        g.setColour (accent.withAlpha (0.22f));
        g.strokePath (value, juce::PathStrokeType (th * 2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (accent);
        g.strokePath (value, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    auto cap = box.reduced (d * 0.08f);
    juce::Path disc; disc.addEllipse (cap);
    juce::DropShadow (juce::Colours::black.withAlpha (0.20f), juce::roundToInt (d * 0.09f),
                      { 0, juce::roundToInt (d * 0.04f) }).drawForPath (g, disc);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white, c.x, cap.getY(),
                                             juce::Colour (0xffe9e9ee), c.x, cap.getBottom(), false));
    g.fillPath (disc);

    const float cr = cap.getWidth() * 0.5f;
    g.setColour (accent);
    g.drawLine ({ c.getPointOnCircumference (cr * 0.72f, angle), c.getPointOnCircumference (cr * 0.92f, angle) }, th);

    if (d > 90.0f)
    {
        g.setColour (ink);
        g.setFont (font (d * 0.24f, true));
        g.drawText (juce::String (juce::roundToInt (s.getValue())), cap, juce::Justification::centred);
    }
}

void BlantoLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool)
{
    if (b.getComponentID() == "flat") return;
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    if (b.getToggleState())
    {
        g.setColour (accent.withAlpha (0.25f));
        g.fillRoundedRectangle (r.expanded (2.0f), 10.0f);
        g.setColour (accent);
    }
    else
        g.setColour (over ? juce::Colour (0xffe6e6ec) : juce::Colours::white);
    g.fillRoundedRectangle (r, 8.0f);
}

void BlantoLook::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool)
{
    g.setColour (b.getToggleState() ? juce::Colours::white : over ? ink : grey);
    g.setFont (font (13.0f, true));
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}

void BlantoLook::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool)
{
    auto r = b.getLocalBounds().toFloat();
    auto pill = r.removeFromRight (42.0f).withSizeKeepingCentre (40.0f, 22.0f);
    g.setColour (grey);
    g.setFont (font (12.0f, true));
    g.drawText (b.getButtonText(), r.withTrimmedRight (6.0f), juce::Justification::centredRight);
    if (b.getToggleState())
    {
        g.setColour (accent.withAlpha (0.25f));
        g.fillRoundedRectangle (pill.expanded (2.0f), 13.0f);
    }
    g.setColour (b.getToggleState() ? accent : juce::Colour (0xffcfcfd6));
    g.fillRoundedRectangle (pill, 11.0f);
    g.setColour (juce::Colours::white);
    g.fillEllipse (b.getToggleState() ? pill.getRight() - 20.0f : pill.getX() + 2.0f, pill.getY() + 2.0f, 18.0f, 18.0f);
}

void Waveform::push (const Slice& s)
{
    history[head] = s;
    head = (head + 1) % size;
}

void Waveform::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (screen);
    g.fillRoundedRectangle (r, 12.0f);

    auto plot = r.reduced (10.0f, 30.0f);
    const float mid = plot.getCentreY(), half = plot.getHeight() * 0.5f, step = plot.getWidth() / (float) (size - 1);

    auto shape = [&] (bool after)
    {
        juce::Path p;
        auto h = [&] (int i)
        {
            const auto& s = history[(head + i) % size];
            return juce::jlimit (0.6f, half, (after ? s.after : s.before) * half);
        };
        p.startNewSubPath (plot.getX(), mid - h (0));
        for (int i = 1; i < size; ++i)      p.lineTo (plot.getX() + step * (float) i, mid - h (i));
        for (int i = size - 1; i >= 0; --i) p.lineTo (plot.getX() + step * (float) i, mid + h (i));
        p.closeSubPath();
        return p;
    };

    const auto louder = shape (true);
    g.setColour (accent.withAlpha (0.25f));
    g.strokePath (louder, juce::PathStrokeType (5.0f));
    g.setColour (accent);
    g.fillPath (louder);
    g.setColour (juce::Colour (0xff56565f));
    g.fillPath (shape (false));

    // ahol levágta a csúcsot
    g.setColour (juce::Colours::white.withAlpha (0.9f));
    for (int i = 0; i < size; ++i)
        if (history[(head + i) % size].shaved)
            g.fillRect (plot.getX() + step * (float) i - step * 0.5f, plot.getY() - 6.0f, step + 0.5f, 2.0f);

    g.setFont (font (11.0f, true));
    auto legend = [&] (float x, juce::Colour c, const char* text)
    {
        g.setColour (c);
        g.fillRoundedRectangle (x, 11.0f, 8.0f, 8.0f, 2.0f);
        g.setColour (juce::Colour (0xffa6a6b0));
        g.drawText (text, juce::Rectangle<float> (x + 13.0f, 8.0f, 60.0f, 14.0f), juce::Justification::centredLeft);
    };
    legend (14.0f, juce::Colour (0xff56565f), "Before");
    legend (80.0f, accent, "Louder");
}

LoudEditor::LoudEditor (LoudProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (wave);

    auto knob = [this] (juce::Slider& s, bool textBox, const char* suffix)
    {
        s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        s.setTextBoxStyle (textBox ? juce::Slider::TextBoxBelow : juce::Slider::NoTextBox, false, 70, 16);
        s.setTextValueSuffix (suffix);
        addAndMakeVisible (s);
        s.lookAndFeelChanged(); // a szövegdoboz a saját színeinket kapja
    };
    knob (loud, false, "");
    knob (mix, false, "");
    knob (input, true, " dB");
    knob (ceiling, true, " dB");
    knob (output, true, " dB");
    mix.setPopupDisplayEnabled (true, true, this);

    auto& s = proc.state;
    loudA    = std::make_unique<SA> (s, "loud", loud);
    mixA     = std::make_unique<SA> (s, "mix", mix);
    inputA   = std::make_unique<SA> (s, "input", input);
    ceilingA = std::make_unique<SA> (s, "ceiling", ceiling);
    outputA  = std::make_unique<SA> (s, "output", output);
    addAndMakeVisible (on);
    addAndMakeVisible (match);
    onA    = std::make_unique<BA> (s, "on", on);
    matchA = std::make_unique<BA> (s, "match", match);

    const char* names[] = { "Soft", "Firm", "Hard" };
    edgeAttachment = std::make_unique<juce::ParameterAttachment> (*s.getParameter ("edge"), [this] (float v)
    {
        for (int i = 0; i < 3; ++i) edge[i].setToggleState (i == juce::roundToInt (v), juce::dontSendNotification);
    });
    for (int i = 0; i < 3; ++i)
    {
        edge[i].setButtonText (names[i]);
        edge[i].onClick = [this, i] { edgeAttachment->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (edge[i]);
    }
    edgeAttachment->sendInitialUpdate();

    for (auto* b : { &prev, &next, &advanced }) { b->setComponentID ("flat"); addAndMakeVisible (*b); }
    prev.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + numPresets - 1) % numPresets); repaint(); };
    next.onClick = [this] { proc.setCurrentProgram ((proc.getCurrentProgram() + 1) % numPresets); repaint(); };
    advanced.onClick = [this] { showAdvanced (! open); };

    showAdvanced (proc.editorWidthAdvanced != 0);
    startTimerHz (30);
}

LoudEditor::~LoudEditor() { setLookAndFeel (nullptr); }

void LoudEditor::showAdvanced (bool shouldOpen)
{
    open = shouldOpen;
    proc.editorWidthAdvanced = open ? 1 : 0;
    advanced.setButtonText (open ? "Advanced -" : "Advanced +");
    for (juce::Component* c : std::initializer_list<juce::Component*> { &input, &ceiling, &output, &match })
        c->setVisible (open);
    setSize (640, open ? 510 : 390);
}

void LoudEditor::timerCallback()
{
    const int ready = proc.fifo.getNumReady();
    {
        const auto scope = proc.fifo.read (ready);
        scope.forEach ([this] (int i)
        {
            wave.push (proc.slices[i]);
            if (proc.slices[i].shaved) shavedHold = 30;
        });
    }
    if (ready > 0) wave.repaint();
    if (shavedHold > 0) --shavedHold;
    repaint (0, 255, getWidth(), 24);
    if (shownProgram != proc.getCurrentProgram()) { shownProgram = proc.getCurrentProgram(); repaint (0, 0, getWidth(), 56); }
}

void LoudEditor::paint (juce::Graphics& g)
{
    g.fillAll (paper);
    g.setColour (ink);
    g.setFont (font (15.0f, true));
    g.drawText ("BLANTO  |  LOUD", 20, 0, 160, 56, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xffe9e9ee));
    g.fillRoundedRectangle (205.0f, 10.0f, 230.0f, 36.0f, 18.0f);
    g.setColour (ink);
    g.setFont (font (14.0f, true));
    g.drawText (proc.getProgramName (proc.getCurrentProgram()), 205, 12, 230, 18, juce::Justification::centred);
    g.setColour (grey);
    g.setFont (font (10.0f));
    g.drawText ("preset " + juce::String (proc.getCurrentProgram() + 1) + " / " + juce::String (numPresets),
                205, 29, 230, 13, juce::Justification::centred);

    g.setFont (font (11.0f, true));
    g.drawText ("MIX", 460, 0, 34, 56, juce::Justification::centredRight);

    g.setColour (shavedHold > 0 ? accent : grey);
    g.fillEllipse (22.0f, 263.0f, 7.0f, 7.0f);
    g.setColour (grey);
    g.setFont (font (12.0f));
    g.drawText (shavedHold > 0 ? "Louder - shaving the tops" : "Louder - nothing shaved yet",
                36, 257, 300, 20, juce::Justification::centredLeft);

    g.setColour (line);
    g.fillRect (16, 281, getWidth() - 32, 1);

    g.setColour (ink);
    g.setFont (font (15.0f, true));
    g.drawText ("LOUD", 165, 312, 120, 20, juce::Justification::centredLeft);
    g.drawText ("EDGE", 385, 298, 120, 20, juce::Justification::centredLeft);
    g.setColour (grey);
    g.setFont (font (12.0f));
    g.drawText ("0 Clean  >  100 Loud", 165, 335, 160, 18, juce::Justification::centredLeft);
    g.drawText ("How hard the tops are shaved", 385, 358, 230, 18, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xffe9e9ee));
    g.fillRoundedRectangle (383.0f, 321.0f, 194.0f, 34.0f, 11.0f);

    if (open)
    {
        g.setColour (line);
        g.fillRect (16, 388, getWidth() - 32, 1);
        g.setColour (grey);
        g.setFont (font (11.0f, true));
        const char* names[] = { "INPUT", "CEILING", "OUTPUT" };
        for (int i = 0; i < 3; ++i)
            g.drawText (names[i], 60 + i * 125, 396, 90, 14, juce::Justification::centred);
    }
}

void LoudEditor::resized()
{
    prev.setBounds (210, 12, 32, 32);
    next.setBounds (398, 12, 32, 32);
    mix.setBounds (498, 11, 34, 34);
    on.setBounds (548, 14, 74, 28);
    wave.setBounds (16, 58, getWidth() - 32, 196);
    loud.setBounds (35, 282, 116, 104);
    for (int i = 0; i < 3; ++i) edge[i].setBounds (385 + i * 63, 323, 64, 30);
    advanced.setBounds (getWidth() - 112, open ? getHeight() - 32 : 358 + 4, 100, 24);
    input.setBounds (60, 412, 90, 86);
    ceiling.setBounds (185, 412, 90, 86);
    output.setBounds (310, 412, 90, 86);
    match.setBounds (450, 436, 140, 28);
}
