#pragma once
// Theme code reused by Blanto plugins; each plugin saves its own theme, edited in its Settings panel.
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>

namespace ui
{
    struct Theme
    {
        enum { accentA, accentB, bg, panel, text, dim, screen, grid, sung, numColours };
        enum { glow, corners, lineWidth, ringWidth, shadowAmount, numAmounts };

        juce::Colour c[numColours];
        float a[numAmounts] { 1.f, 1.f, 3.4f, 4.f, 1.f };
        int knob = 0;          // soft, flat, dark
        int version = 0;

        juce::Colour line() const   { return c[panel].interpolatedWith (c[text], 0.10f); }
        juce::Colour glowColour() const { return c[accentB].interpolatedWith (c[accentA], 0.35f); }
        juce::Colour onAccent() const
        { return c[accentA].interpolatedWith (c[accentB], 0.6f).getPerceivedBrightness() < 0.62f ? juce::Colours::white : juce::Colour (0xff15171a); }
        float radius (float h) const { return juce::jmin (h / 2.f, 2.f + a[corners] * 22.f); }

        juce::ColourGradient across (juce::Rectangle<float> r) const
        { return { c[accentA], r.getX(), r.getY(), c[accentB], r.getRight(), r.getBottom(), false }; }

        static juce::StringArray presetNames() { return { "Violet", "Mint", "Midnight", "Candy", "Lime", "Mono" }; }

        void preset (int i)
        {
            static const juce::uint32 p[6][numColours] = {
              { 0xffe5cdc3, 0xff6047e0, 0xfff7f8f5, 0xffffffff, 0xff15171a, 0xff8a8f96, 0xff0b0c0e, 0xff23262b, 0xff8a8f96 },
              { 0xffe8c8f0, 0xffa0f1ea, 0xfff7f8f5, 0xffffffff, 0xff15171a, 0xff8a8f96, 0xff0b0c0e, 0xff23262b, 0xff8a8f96 },
              { 0xff6366f1, 0xffa1ecf7, 0xff101114, 0xff1a1c21, 0xfff2f3f5, 0xff80858d, 0xff060708, 0xff1f2228, 0xffffffff },
              { 0xfffcd2f5, 0xffff5fc8, 0xfffff7fd, 0xffffffff, 0xff2a1526, 0xff9a8496, 0xff160b14, 0xff33202f, 0xffffffff },
              { 0xffc8ed6c, 0xffbde272, 0xfff7f8f5, 0xffffffff, 0xff15171a, 0xff8a8f96, 0xff0b0c0e, 0xff23262b, 0xffffffff },
              { 0xff55585e, 0xff15171a, 0xffececea, 0xfffafaf9, 0xff15171a, 0xff8a8c90, 0xffffffff, 0xffe8e8e6, 0xffb9bbbf } };
            i = juce::jlimit (0, 5, i);
            for (int k = 0; k < numColours; ++k) c[k] = juce::Colour (p[i][k]);
            ++version;
        }

        juce::String toCode() const
        {
            juce::StringArray s { "BLANTO1" };
            for (auto col : c) s.add (col.toString());
            for (auto v : a)   s.add (juce::String (v, 2));
            s.add (juce::String (knob));
            return s.joinIntoString (",");
        }

        bool fromCode (const juce::String& code)
        {
            auto s = juce::StringArray::fromTokens (code.trim(), ",", "");
            if (s.size() != 2 + numColours + numAmounts || s[0] != "BLANTO1") return false;
            for (int k = 0; k < numColours; ++k) c[k] = juce::Colour::fromString (s[1 + k]).withAlpha (1.f);
            static const float lo[numAmounts] { 0, 0, 1, 2, 0 }, hi[numAmounts] { 2, 1, 7, 12, 2 };
            for (int k = 0; k < numAmounts; ++k) a[k] = juce::jlimit (lo[k], hi[k], s[1 + numColours + k].getFloatValue());
            knob = juce::jlimit (0, 2, s[1 + numColours + numAmounts].getIntValue());
            ++version;
            return true;
        }

        static juce::PropertiesFile::Options file()
        {
            juce::PropertiesFile::Options o;
            o.applicationName = JucePlugin_Name;   // separate theme file per plugin
            o.folderName = "Blanto"; o.filenameSuffix = "settings";
            o.osxLibrarySubFolder = "Application Support";
            return o;
        }
        void load() { preset (0); juce::PropertiesFile f (file()); fromCode (f.getValue ("theme")); }
        void save() const { juce::PropertiesFile f (file()); f.setValue ("theme", toCode()); f.saveIfNeeded(); }
    };

    inline Theme& theme()
    {
        static Theme t = [] { Theme x; x.load(); return x; }();
        return t;
    }

    inline void shadow (juce::Graphics& g, const juce::Path& p, juce::Colour c, int radius, int dy = 0)
    { if (c.getAlpha() > 0) juce::DropShadow (c, radius, { 0, dy }).drawForPath (g, p); }

    inline juce::Font font (float h, bool bold = false)
    { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }

    // small drawing of the plugin in a given theme
    struct ThemeCard : juce::Button
    {
        Theme look;
        juce::TextButton remove { "x" };

        ThemeCard (const juce::String& name, const Theme& t) : juce::Button (name), look (t) { addAndMakeVisible (remove); }
        void resized() override { remove.setBounds (getWidth() - 26, getHeight() - 24, 24, 22); }

        void paintButton (juce::Graphics& g, bool over, bool) override
        {
            auto& t = look;
            const auto r = getLocalBounds().toFloat().reduced (2.f);
            const float corner = juce::jmin (16.f, t.radius (32.f));
            g.setColour (t.c[Theme::bg]); g.fillRoundedRectangle (r, corner);
            g.setColour (over ? t.c[Theme::accentB] : t.line()); g.drawRoundedRectangle (r, corner, over ? 2.f : 1.f);

            const juce::Rectangle<float> screen (10.f, 10.f, (float) getWidth() - 20.f, 36.f);
            g.setColour (t.c[Theme::screen]); g.fillRoundedRectangle (screen, juce::jmin (10.f, t.radius (20.f)));
            auto wave = [&] (float offset)
            {
                juce::Path p;
                for (int x = 0; x <= (int) screen.getWidth() - 12; x += 3)
                {
                    const float y = screen.getCentreY() + 7.f * std::sin (x * 0.09f) + offset;
                    if (x == 0) p.startNewSubPath (screen.getX() + 6, y); else p.lineTo (screen.getX() + 6 + x, y);
                }
                return p;
            };
            g.setGradientFill (t.across (screen));
            g.strokePath (wave (1.5f), juce::PathStrokeType (juce::jmin (4.f, t.a[Theme::lineWidth])));
            g.setColour (t.c[Theme::sung]);
            g.strokePath (wave (-2.f), juce::PathStrokeType (1.2f));

            for (int i = 0; i < 3; ++i)
            {
                const float cx = 28.f + i * 36.f, cy = 66.f;
                const auto face = t.knob == 2 ? juce::Colour (0xff1b1d22) : t.c[Theme::panel];
                g.setColour (face); g.fillEllipse (cx - 10, cy - 10, 20, 20);
                juce::Path arc; arc.addCentredArc (cx, cy, 12.f, 12.f, 0.f, -2.5f, -0.8f + i * 1.3f, true);
                g.setGradientFill (t.across ({ cx - 12, cy, 24, 1 }));
                g.strokePath (arc, juce::PathStrokeType (3.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            g.setColour (t.c[Theme::text]); g.setFont (font (12.f, true));
            g.drawText (getName(), 10, getHeight() - 24, getWidth() - 40, 20, juce::Justification::centredLeft);
        }
    };

    // the user's saved themes, one "name<TAB>code" per line in this plugin's settings file
    struct ThemeLibrary : juce::Component
    {
        std::function<void()> onApply;
        juce::TextEditor name;
        juce::TextButton save { "Save current" };
        juce::Viewport view;
        juce::Component grid;
        juce::OwnedArray<ThemeCard> cards;

        ThemeLibrary()
        {
            name.setTextToShowWhenEmpty ("Theme name...", juce::Colours::grey);
            name.setInputRestrictions (20);
            name.setJustification (juce::Justification::centredLeft);
            name.onReturnKey = [this] { add(); };
            save.onClick = [this] { add(); };
            view.setViewedComponent (&grid, false);
            view.setScrollBarsShown (true, false);
            addAndMakeVisible (name); addAndMakeVisible (save); addAndMakeVisible (view);
            rebuild();
        }

        static juce::StringArray read()
        {
            juce::PropertiesFile f (Theme::file());
            auto s = juce::StringArray::fromLines (f.getValue ("saved"));
            s.removeEmptyStrings();
            return s;
        }

        static void write (const juce::StringArray& s)
        {
            juce::PropertiesFile f (Theme::file());
            f.setValue ("saved", s.joinIntoString ("\n"));
            f.saveIfNeeded();
        }

        void add()
        {
            auto entries = read();
            auto title = name.getText().removeCharacters ("\t\r\n").trim();
            for (int n = entries.size() + 1; title.isEmpty(); ++n)
            {
                title = "Theme " + juce::String (n);
                for (auto& e : entries) if (e.upToFirstOccurrenceOf ("\t", false, false) == title) title.clear();
            }
            for (int i = entries.size(); --i >= 0;)     // same name replaces the old one
                if (entries[i].upToFirstOccurrenceOf ("\t", false, false) == title) entries.remove (i);
            entries.insert (0, title + "\t" + theme().toCode());
            write (entries);
            name.clear();
            rebuild();
        }

        void rebuild()
        {
            cards.clear();
            for (auto& e : read())
            {
                const auto title = e.upToFirstOccurrenceOf ("\t", false, false);
                const auto code = e.fromFirstOccurrenceOf ("\t", false, false);
                Theme t = theme();
                if (! t.fromCode (code)) continue;
                auto* card = cards.add (new ThemeCard (title, t));
                card->onClick = [this, code] { theme().fromCode (code); if (onApply) onApply(); };
                card->remove.onClick = [this, title]
                {
                    // rebuild afterwards: this button lives inside the card being removed
                    juce::Component::SafePointer<ThemeLibrary> self (this);
                    juce::MessageManager::callAsync ([self, title]
                    {
                        if (self == nullptr) return;
                        auto entries = read();
                        for (int i = entries.size(); --i >= 0;)
                            if (entries[i].upToFirstOccurrenceOf ("\t", false, false) == title) entries.remove (i);
                        write (entries);
                        self->rebuild();
                    });
                };
                grid.addAndMakeVisible (card);
            }
            layoutCards();
            repaint();
        }

        void layoutCards()
        {
            const int w = 142, rows = (cards.size() + 3) / 4;
            grid.setSize (4 * w, juce::jmax (1, rows * 108));
            for (int i = 0; i < cards.size(); ++i) cards[i]->setBounds ((i % 4) * w, (i / 4) * 108, w - 6, 102);
        }

        void resized() override
        {
            name.setBounds (0, 0, 420, 30);
            save.setBounds (430, 1, getWidth() - 430, 28);
            view.setBounds (0, 40, getWidth(), getHeight() - 40);
            layoutCards();
        }

        void paintOverChildren (juce::Graphics& g) override
        {
            if (! cards.isEmpty()) return;
            g.setColour (theme().c[Theme::dim]); g.setFont (font (13.f));
            g.drawText ("No saved themes yet. Set your colours, then press Save current.", view.getBounds(), juce::Justification::centred);
        }
    };

    class SettingsPanel : public juce::Component, private juce::ChangeListener
    {
    public:
        std::function<void()> onChange;

        SettingsPanel()
        {
            const auto names = Theme::presetNames();
            for (int i = 0; i < 6; ++i) button (presets[i], names[i], [this, i] { theme().preset (i); changed(); sync(); });
            static const char* colourNames[] = { "Accent 1", "Accent 2", "Background", "Panels", "Text", "Labels", "Visual", "Grid", "Sung line" };
            for (int i = 0; i < Theme::numColours; ++i) button (colours[i], colourNames[i], [this, i] { selected = i; sync(); });
            static const char* knobNames[] = { "Soft", "Flat", "Dark" };
            for (int i = 0; i < 3; ++i) button (knobs[i], knobNames[i], [this, i] { theme().knob = i; ++theme().version; changed(); sync(); });
            button (random, "Random", [this] { randomise(); changed(); sync(); });
            button (reset, "Reset", [this] { auto& t = theme(); t = Theme(); t.preset (0); t.version = ++resets + 1000; changed(); sync(); });
            button (copy, "Copy theme", [] { juce::SystemClipboard::copyTextToClipboard (theme().toCode()); });
            button (paste, "Paste theme", [this] { if (theme().fromCode (juce::SystemClipboard::getTextFromClipboard())) { changed(); sync(); } });

            static const float lo[] { 0, 0, 1, 2, 0 }, hi[] { 2, 1, 7, 12, 2 };
            for (int i = 0; i < Theme::numAmounts; ++i)
            {
                auto& s = sliders[i];
                s.setSliderStyle (juce::Slider::LinearHorizontal);
                s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
                s.setRange (lo[i], hi[i]);
                s.onValueChange = [this, i] { theme().a[i] = (float) sliders[i].getValue(); ++theme().version; changed(); };
                addAndMakeVisible (s);
            }
            picker.addChangeListener (this);
            addAndMakeVisible (picker);
            button (mine, "My themes", [this] { showLibrary (! library.isVisible()); });
            library.onApply = [this] { changed(); sync(); };
            addChildComponent (library);
            sync();
        }

        ~SettingsPanel() override { picker.removeChangeListener (this); }

        void showLibrary (bool open)
        {
            for (auto* comp : getChildren())
                comp->setVisible (! open);
            for (auto& b : presets) b.setVisible (true);
            mine.setVisible (true);
            library.setVisible (open);
            mine.setToggleState (open, juce::dontSendNotification);
            if (open) library.rebuild();
            repaint();
        }

        void sync()
        {
            auto& t = theme();
            picker.setColour (juce::ColourSelector::backgroundColourId, t.c[Theme::panel]);
            picker.setColour (juce::ColourSelector::labelTextColourId, t.c[Theme::text]);
            picker.setCurrentColour (t.c[selected], juce::dontSendNotification);
            for (int i = 0; i < Theme::numColours; ++i) colours[i].setToggleState (i == selected, juce::dontSendNotification);
            for (int i = 0; i < 3; ++i) knobs[i].setToggleState (i == t.knob, juce::dontSendNotification);
            for (int i = 0; i < Theme::numAmounts; ++i) sliders[i].setValue (t.a[i], juce::dontSendNotification);
            repaint();
        }

        void paint (juce::Graphics& g) override
        {
            auto& t = theme();
            const auto card = getLocalBounds().toFloat().reduced (20.f, 4.f);
            juce::Path p; p.addRoundedRectangle (card, t.radius (44.f));
            shadow (g, p, juce::Colours::black.withAlpha (juce::jmin (1.f, 0.12f * t.a[Theme::shadowAmount])), 16, 5);
            g.setColour (t.c[Theme::panel]); g.fillPath (p);
            static const char* labels[] = { "Glow", "Corners", "Line", "Knob ring", "Shadow" };
            g.setColour (t.c[Theme::dim]); g.setFont (font (12.f, true));
            if (! library.isVisible())
                for (int i = 0; i < Theme::numAmounts; ++i) g.drawText (labels[i], 468, 48 + i * 50, 140, 16, juce::Justification::centredLeft);
        }

        void resized() override
        {
            for (int i = 0; i < 6; ++i) presets[i].setBounds (30 + i * 80, 12, 78, 28);
            mine.setBounds (512, 12, 100, 28);
            library.setBounds (36, 50, 568, 256);
            for (int i = 0; i < Theme::numColours; ++i) colours[i].setBounds (32 + (i % 2) * 108, 50 + (i / 2) * 29, 106, 27);
            for (int i = 0; i < 3; ++i) knobs[i].setBounds (32 + i * 72, 202, 70, 28);
            random.setBounds (32, 244, 106, 28); reset.setBounds (140, 244, 106, 28);
            copy.setBounds (32, 276, 106, 28);   paste.setBounds (140, 276, 106, 28);
            picker.setBounds (258, 50, 196, 254);
            for (int i = 0; i < Theme::numAmounts; ++i) sliders[i].setBounds (460, 66 + i * 50, 156, 24);
        }

    private:
        void button (juce::TextButton& b, const juce::String& name, std::function<void()> f)
        { b.setButtonText (name); b.onClick = std::move (f); addAndMakeVisible (b); }

        void changed() { theme().save(); if (onChange) onChange(); repaint(); }

        void changeListenerCallback (juce::ChangeBroadcaster*) override
        { theme().c[selected] = picker.getCurrentColour(); ++theme().version; changed(); }

        // keeps text readable: picks a light or dark base, then two related accents
        void randomise()
        {
            auto& r = juce::Random::getSystemRandom();
            const float h = r.nextFloat();
            const bool dark = r.nextBool();
            auto& t = theme();
            t.c[Theme::accentA] = juce::Colour::fromHSV (h, 0.35f + 0.4f * r.nextFloat(), 0.97f, 1.f);
            t.c[Theme::accentB] = juce::Colour::fromHSV (std::fmod (h + 0.1f + 0.25f * r.nextFloat(), 1.f), 0.65f, 0.92f, 1.f);
            t.c[Theme::bg]     = juce::Colour::fromHSV (h, 0.06f, dark ? 0.09f : 0.97f, 1.f);
            t.c[Theme::panel]  = juce::Colour::fromHSV (h, 0.05f, dark ? 0.13f : 1.0f, 1.f);
            t.c[Theme::text]   = juce::Colour::fromHSV (h, 0.08f, dark ? 0.95f : 0.10f, 1.f);
            t.c[Theme::screen] = juce::Colour::fromHSV (h, 0.2f, 0.05f, 1.f);
            t.c[Theme::grid]   = juce::Colour::fromHSV (h, 0.15f, 0.16f, 1.f);
            t.c[Theme::sung]   = juce::Colours::white;
            ++t.version;
        }

        juce::TextButton presets[6], colours[Theme::numColours], knobs[3], random, reset, copy, paste;
        juce::Slider sliders[Theme::numAmounts];
        juce::ColourSelector picker { juce::ColourSelector::showColourAtTop | juce::ColourSelector::editableColour
                                      | juce::ColourSelector::showColourspace, 4, 6 };
        int selected = Theme::accentA, resets = 0;
        juce::TextButton mine;
        ThemeLibrary library;
    };
}
