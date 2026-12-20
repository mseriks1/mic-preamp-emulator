#include "PluginEditor.h"

#include "../PluginProcessor.h"

#include <BrandData.h>

namespace mpe::ui
{
namespace
{
    juce::String utf8 (const std::string& s) { return juce::String::fromUTF8 (s.data(), (int) s.size()); }

    juce::String formatDistance (double cm) { return juce::String (cm, cm < 10.0 ? 1 : 0) + " cm"; }
    juce::String formatDb (double db) { return (db > 0.05 ? "+" : "") + juce::String (db, 1) + " dB"; }
    juce::String formatPercent (double p) { return juce::String (juce::roundToInt (p)) + " %"; }
    juce::String formatSpl (double spl) { return juce::String (spl, 0) + " dB SPL"; }

    juce::String micGroup (const juce::String& name, bool isSource)
    {
        if (name.startsWith ("None"))
            return {};
        if (isSource)
        {
            if (name.startsWith ("DYN")) return "Dynamic";
            if (name.startsWith ("LDC")) return "Condenser";
            if (name.startsWith ("USB")) return "USB";
            return "Phone, laptop and other";
        }
        if (name.startsWith ("LD")) return name.contains ("Tube") ? "Large-diaphragm tube" : "Large-diaphragm solid-state";
        if (name.startsWith ("SD")) return "Small-diaphragm";
        if (name.startsWith ("RB")) return "Ribbon";
        if (name.startsWith ("DN")) return "Dynamic";
        return "Other";
    }

    // Adds items in profile order, with a heading wherever the group changes.
    // The attachment selects by item index, which headings do not affect.
    void fillMicMenu (juce::ComboBox& menu, const std::vector<MicProfile>& list, bool isSource)
    {
        juce::String lastGroup;
        int id = 1;
        for (const auto& p : list)
        {
            const auto name = utf8 (p.name);
            const auto group = micGroup (name, isSource);
            if (group.isNotEmpty() && group != lastGroup)
                menu.addSectionHeading (group);
            lastGroup = group;
            menu.addItem (name, id++);
        }
    }

    template <typename List>
    const typename List::value_type* selected (const List& list, int index)
    {
        return juce::isPositiveAndBelow (index, (int) list.size()) ? &list[(size_t) index] : nullptr;
    }

    void drawScrew (juce::Graphics& g, juce::Point<float> c, float r)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb9bcc2), c.x - r, c.y - r, juce::Colour (0xff4a4d53), c.x + r, c.y + r, false));
        g.fillEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
        g.setColour (juce::Colour (0xff2a2c30));
        g.drawLine ({ c.translated (-r * 0.6f, -r * 0.3f), c.translated (r * 0.6f, r * 0.3f) }, 1.6f);
    }

    void panel (juce::Graphics& g, juce::Rectangle<float> b)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1f232a), b.getX(), b.getY(), colours::card, b.getX(), b.getBottom(), false));
        g.fillRoundedRectangle (b, 16.0f);
        g.setColour (colours::cardEdge);
        g.drawRoundedRectangle (b.reduced (0.5f), 16.0f, 1.0f);
    }
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& titleText,
            std::function<juce::String (double)> format, const juce::String& tooltip, bool bipolar, bool metal)
{
    title.setText (titleText.toUpperCase(), juce::dontSendNotification);
    title.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    title.setColour (juce::Label::textColourId, metal ? juce::Colour (0xffcfc8b8) : colours::textDim);
    title.setJustificationType (juce::Justification::centred);
    title.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (title);

    slider.getProperties().set ("bipolar", bipolar);
    slider.getProperties().set ("metal", metal);
    slider.setTooltip (tooltip);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 110, 20);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setMouseDragSensitivity (220);
    addAndMakeVisible (slider);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);
    slider.textFromValueFunction = std::move (format);
    slider.valueFromTextFunction = [] (const juce::String& t) { return t.retainCharacters ("-+.0123456789").getDoubleValue(); };
    slider.updateText();

    // Double-click returns to the default value.
    if (auto* param = state.getParameter (paramId))
        slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

void Knob::resized()
{
    auto b = getLocalBounds();
    title.setBounds (b.removeFromTop (18));
    slider.setBounds (b);
}

//==============================================================================
MicPanel::MicPanel (juce::String headingText, juce::String subheadingText, bool target)
    : art (target), heading (std::move (headingText)), subheading (std::move (subheadingText)), isTarget (target)
{
    addAndMakeVisible (art);
    addAndMakeVisible (menu);
    description.setFont (juce::FontOptions (13.5f));
    description.setColour (juce::Label::textColourId, colours::textDim);
    description.setJustificationType (juce::Justification::centredTop);
    description.setMinimumHorizontalScale (1.0f);
    addAndMakeVisible (description);
}

void MicPanel::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    panel (g, b);

    // Spotlight on the stage floor under the mic.
    const auto stage = art.getBounds().toFloat();
    if (isTarget)
    {
        g.setGradientFill (juce::ColourGradient (colours::accent.withAlpha (0.10f), stage.getCentreX(), stage.getY(),
                                                 colours::accent.withAlpha (0.0f), stage.getCentreX(), stage.getBottom() + 10.0f, false));
        juce::Path cone;
        cone.startNewSubPath (stage.getCentreX() - 20.0f, b.getY() + 54.0f);
        cone.lineTo (stage.getCentreX() + 20.0f, b.getY() + 54.0f);
        cone.lineTo (stage.getRight() - 10.0f, stage.getBottom());
        cone.lineTo (stage.getX() + 10.0f, stage.getBottom());
        cone.closeSubPath();
        g.fillPath (cone);
    }

    g.setColour (isTarget ? colours::accent : colours::textDim);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText (isTarget ? "SOUNDS LIKE" : "RECORDED ON", juce::Rectangle<float> (0.0f, 16.0f, b.getWidth(), 14.0f), juce::Justification::centred);
    g.setColour (colours::text);
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText (heading.toUpperCase(), juce::Rectangle<float> (0.0f, 30.0f, b.getWidth(), 22.0f), juce::Justification::centred);
}

void MicPanel::resized()
{
    auto b = getLocalBounds().reduced (18, 0);
    b.removeFromTop (58);
    art.setBounds (b.removeFromTop (140));
    b.removeFromTop (10);
    menu.setBounds (b.removeFromTop (36));
    b.removeFromTop (8);
    description.setBounds (b.removeFromTop (40));

    if (knobs.empty())
        return;
    auto row = b.withTrimmedBottom (10);
    const int w = row.getWidth() / (int) knobs.size();
    for (auto& k : knobs)
        k->setBounds (row.removeFromLeft (w).withSizeKeepingCentre (juce::jmin (w, 120), row.getHeight()));
}

//==============================================================================
void ToneCurve::setCurve (std::vector<float> db, juce::String from, juce::String to)
{
    curve = std::move (db);
    fromName = std::move (from);
    toName = std::move (to);
    repaint();
}

void ToneCurve::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    panel (g, b);

    g.setColour (colours::accent);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("SOUND TRANSFORM", juce::Rectangle<float> (0.0f, 16.0f, b.getWidth(), 14.0f), juce::Justification::centred);
    g.setColour (colours::text);
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText (fromName + "  \xe2\x86\x92  " + toName, juce::Rectangle<float> (0.0f, 30.0f, b.getWidth(), 22.0f), juce::Justification::centred);
    g.setColour (colours::textDim);
    g.setFont (juce::FontOptions (12.5f));
    g.drawText ("Tone change applied, relative to 1 kHz", juce::Rectangle<float> (0.0f, 52.0f, b.getWidth(), 16.0f), juce::Justification::centred);

    auto plot = b.reduced (22.0f).withTrimmedTop (60.0f).withTrimmedBottom (56.0f).withTrimmedLeft (22.0f);
    g.setColour (juce::Colour (0xff15181d));
    g.fillRoundedRectangle (plot.expanded (6.0f), 10.0f);

    float range = 12.0f;
    for (auto v : curve)
        range = juce::jmax (range, std::ceil (std::abs (v) / 6.0f) * 6.0f);
    range = juce::jmin (range, 24.0f);

    auto xOf = [&] (double f) { return plot.getX() + plot.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0)); };
    auto yOf = [&] (float db) { return plot.getCentreY() - plot.getHeight() * 0.5f * juce::jlimit (-1.0f, 1.0f, db / range); };

    g.setFont (juce::FontOptions (11.0f));
    for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 })
    {
        const auto x = xOf (f);
        g.setColour (colours::cardEdge.withAlpha (0.7f));
        g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
        g.setColour (colours::textDim);
        g.drawText (f >= 1000.0 ? juce::String ((int) (f / 1000.0)) + "k" : juce::String ((int) f),
                    juce::Rectangle<float> (x - 20.0f, plot.getBottom() + 6.0f, 40.0f, 14.0f), juce::Justification::centred);
    }
    for (float db = -range; db <= range + 0.1f; db += range / 2.0f)
    {
        const auto y = yOf (db);
        g.setColour (std::abs (db) < 0.01f ? colours::textDim.withAlpha (0.6f) : colours::cardEdge.withAlpha (0.7f));
        g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
        g.setColour (colours::textDim);
        g.drawText ((db > 0 ? "+" : "") + juce::String ((int) db), juce::Rectangle<float> (plot.getX() - 40.0f, y - 7.0f, 32.0f, 14.0f),
                    juce::Justification::centredRight);
    }

    if ((int) curve.size() != points)
        return;

    juce::Path line, area;
    for (int i = 0; i < points; ++i)
    {
        const juce::Point<float> pt (xOf (frequencyAt (i)), yOf (curve[(size_t) i]));
        if (i == 0) { line.startNewSubPath (pt); area.startNewSubPath (pt.x, yOf (0.0f)); }
        else line.lineTo (pt);
        area.lineTo (pt);
    }
    area.lineTo (plot.getRight(), yOf (0.0f));
    area.closeSubPath();

    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (plot.toNearestInt());
        g.setGradientFill (juce::ColourGradient (colours::accent.withAlpha (0.28f), 0.0f, plot.getY(),
                                                 colours::accent.withAlpha (0.02f), 0.0f, plot.getCentreY(), false));
        g.fillPath (area);
        g.setColour (colours::accent.withAlpha (0.18f));
        g.strokePath (line, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (colours::accent);
        g.strokePath (line, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Signal flow under the graph.
    const juce::StringArray steps { "YOUR MIC", "MIC REMOVED", "TARGET CAPSULE + ELECTRONICS", "PREAMP" };
    auto row = juce::Rectangle<float> (b.getX() + 22.0f, b.getBottom() - 40.0f, b.getWidth() - 44.0f, 24.0f);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    float total = 0.0f;
    juce::Array<float> widths;
    for (auto& s : steps)
    {
        const auto w = juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), s) + 20.0f;
        widths.add (w);
        total += w;
    }
    const float gap = (row.getWidth() - total) / (float) (steps.size() - 1);
    float x = row.getX();
    for (int i = 0; i < steps.size(); ++i)
    {
        const auto chip = juce::Rectangle<float> (x, row.getY(), widths[i], row.getHeight());
        g.setColour (i == 2 ? colours::accent.withAlpha (0.18f) : colours::control);
        g.fillRoundedRectangle (chip, 12.0f);
        g.setColour (i == 2 ? colours::accent : colours::textDim);
        g.drawText (steps[i], chip, juce::Justification::centred);
        if (i < steps.size() - 1)
        {
            const auto ax = chip.getRight() + gap / 2.0f;
            juce::Path arrow;
            arrow.startNewSubPath (ax - 3.0f, chip.getCentreY() - 4.0f);
            arrow.lineTo (ax + 2.0f, chip.getCentreY());
            arrow.lineTo (ax - 3.0f, chip.getCentreY() + 4.0f);
            g.setColour (colours::accent);
            g.strokePath (arrow, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        x = chip.getRight() + gap;
    }
}

//==============================================================================
void VuMeter::push (float rms, float peak)
{
    const auto target = juce::Decibels::gainToDecibels (rms, -60.0f) + 18.0f;
    vu += 0.35f * (target - vu); // about 300 ms to settle at 30 Hz, like a VU
    if (peak > 0.89f) { peakHold = 1.0f; peakFrames = 20; }
    else if (--peakFrames <= 0) peakHold = juce::jmax (0.0f, peakHold - 0.1f);
    repaint();
}

void VuMeter::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    // Bezel.
    g.setColour (juce::Colour (0xff0b0c0e));
    g.fillRoundedRectangle (b, 8.0f);
    const auto face = b.reduced (5.0f);
    juce::ColourGradient cream (juce::Colour (0xfff4e9c8), face.getCentreX(), face.getY(), juce::Colour (0xffd9c79a), face.getCentreX(), face.getBottom(), false);
    g.setGradientFill (cream);
    g.fillRoundedRectangle (face, 5.0f);

    constexpr float span = 0.72f; // radians each side of vertical
    const float r = juce::jmin (face.getHeight() * 0.92f, (face.getWidth() * 0.5f - 16.0f) / (1.02f * std::sin (span)));
    const juce::Point<float> pivot (face.getCentreX(), face.getY() + 18.0f + r * 1.02f);
    auto angleFor = [] (float v)
    {
        const auto x = std::pow (10.0f, juce::jlimit (-22.0f, 3.5f, v) / 20.0f);
        const auto t = (x - 0.08f) / (1.413f - 0.08f);
        return -span + 2.0f * span * juce::jlimit (-0.02f, 1.02f, t);
    };

    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (face.toNearestInt());

        juce::Path scale, red;
        scale.addCentredArc (pivot.x, pivot.y, r * 0.86f, r * 0.86f, 0.0f, angleFor (-20.0f), angleFor (0.0f), true);
        red.addCentredArc (pivot.x, pivot.y, r * 0.86f, r * 0.86f, 0.0f, angleFor (0.0f), angleFor (3.0f), true);
        g.setColour (juce::Colour (0xff2a2620));
        g.strokePath (scale, juce::PathStrokeType (1.4f));
        g.setColour (juce::Colour (0xffc0392b));
        g.strokePath (red, juce::PathStrokeType (4.0f));

        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        for (float v : { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f, -2.0f, -1.0f, 0.0f, 1.0f, 2.0f, 3.0f })
        {
            const auto a = angleFor (v);
            const auto iv = juce::roundToInt (v);
            const bool major = iv == -20 || iv == -10 || iv == -5 || iv == -3 || iv == 0 || iv == 3;
            g.setColour (v > 0.0f ? juce::Colour (0xffc0392b) : juce::Colour (0xff2a2620));
            g.drawLine ({ pivot.getPointOnCircumference (r * 0.86f, a), pivot.getPointOnCircumference (r * (major ? 0.94f : 0.91f), a) }, 1.3f);
            if (major)
                g.drawText (v > 0.0f ? "+" + juce::String ((int) v) : juce::String ((int) v),
                            juce::Rectangle<float> (24.0f, 12.0f).withCentre (pivot.getPointOnCircumference (r * 1.02f, a)),
                            juce::Justification::centred);
        }

        g.setColour (juce::Colour (0xff2a2620));
        g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
        g.drawText ("VU", juce::Rectangle<float> (face.getX(), face.getBottom() - 30.0f, face.getWidth(), 18.0f), juce::Justification::centred);
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        g.drawText (label, face.reduced (8.0f, 6.0f), juce::Justification::bottomLeft);

        // Needle.
        const auto a = angleFor (vu);
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.drawLine ({ pivot.translated (3.0f, 2.0f), pivot.getPointOnCircumference (r * 0.97f, a).translated (3.0f, 2.0f) }, 1.6f);
        g.setColour (juce::Colour (0xff141210));
        g.drawLine ({ pivot, pivot.getPointOnCircumference (r * 0.97f, a) }, 1.5f);
    }

    // Glass reflection.
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.20f), face.getX(), face.getY(),
                                             juce::Colours::transparentWhite, face.getX(), face.getCentreY(), false));
    g.fillRoundedRectangle (face.withHeight (face.getHeight() * 0.45f), 5.0f);

    // Peak lamp.
    const auto lamp = juce::Rectangle<float> (8.0f, 8.0f).withPosition (face.getRight() - 16.0f, face.getY() + 8.0f);
    g.setColour (juce::Colour (0xff5a1a14).interpolatedWith (juce::Colour (0xffff4433), peakHold));
    g.fillEllipse (lamp);
    if (peakHold > 0.0f)
    {
        g.setColour (juce::Colour (0xffff4433).withAlpha (0.35f * peakHold));
        g.fillEllipse (lamp.expanded (4.0f));
    }
}

//==============================================================================
RackUnit::RackUnit()
{
    addAndMakeVisible (menu);
    description.setFont (juce::FontOptions (13.0f));
    description.setColour (juce::Label::textColourId, juce::Colour (0xffa9a394));
    description.setJustificationType (juce::Justification::topLeft);
    description.setMinimumHorizontalScale (1.0f);
    addAndMakeVisible (description);
    addAndMakeVisible (selfNoise);
    addAndMakeVisible (autoGain);
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
}

void RackUnit::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (b.translated (0.0f, 4.0f), 6.0f);

    // Brushed faceplate.
    juce::ColourGradient plate (juce::Colour (0xff34363b), 0.0f, b.getY(), juce::Colour (0xff1c1d20), 0.0f, b.getBottom(), false);
    plate.addColour (0.08, juce::Colour (0xff2c2e33));
    g.setGradientFill (plate);
    g.fillRoundedRectangle (b, 6.0f);
    juce::Random rng (7);
    for (float y = b.getY() + 2.0f; y < b.getBottom() - 2.0f; y += 2.0f)
    {
        g.setColour (juce::Colours::white.withAlpha (0.012f + 0.02f * rng.nextFloat()));
        g.drawHorizontalLine ((int) y, b.getX() + 4.0f, b.getRight() - 4.0f);
    }
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawHorizontalLine ((int) b.getY() + 1, b.getX() + 6.0f, b.getRight() - 6.0f);

    // Rack ears with slotted holes and screws.
    for (float x : { b.getX() + 20.0f, b.getRight() - 20.0f })
    {
        for (float y : { b.getY() + 28.0f, b.getBottom() - 28.0f })
        {
            g.setColour (juce::Colour (0xff0c0d0f));
            g.fillRoundedRectangle (juce::Rectangle<float> (22.0f, 12.0f).withCentre ({ x, y }), 6.0f);
            drawScrew (g, { x, y }, 5.0f);
        }
    }
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.drawVerticalLine ((int) b.getX() + 40, b.getY() + 4.0f, b.getBottom() - 4.0f);
    g.drawVerticalLine ((int) b.getRight() - 41, b.getY() + 4.0f, b.getBottom() - 4.0f);

    // Engraved labels and the power lamp.
    const auto left = menu.getBounds().toFloat();
    g.setColour (juce::Colour (0xffcfc8b8));
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("MIC PREAMP", juce::Rectangle<float> (left.getX(), b.getY() + 16.0f, 200.0f, 16.0f), juce::Justification::centredLeft);
    const auto lamp = juce::Rectangle<float> (10.0f, 10.0f).withCentre ({ left.getRight() - 6.0f, b.getY() + 24.0f });
    g.setColour (colours::accent.withAlpha (0.35f));
    g.fillEllipse (lamp.expanded (5.0f));
    g.setColour (colours::accent.brighter (0.3f));
    g.fillEllipse (lamp);
    g.setColour (juce::Colour (0xff8a8577));
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.drawText ("POWER", juce::Rectangle<float> (left.getRight() - 80.0f, b.getY() + 16.0f, 62.0f, 16.0f), juce::Justification::centredRight);

    // Drive lamp: lights up as the peaks reach the preamp's maximum output (where it saturates).
    if (drive != nullptr)
    {
        const auto d = drive->getBounds().toFloat();
        const auto led = juce::Rectangle<float> (9.0f, 9.0f).withCentre ({ d.getCentreX() + 40.0f, d.getY() + 9.0f });
        const auto hot = juce::Colour (0xffff5a36);
        if (driveGlow > 0.01f)
        {
            g.setColour (hot.withAlpha (0.45f * driveGlow));
            g.fillEllipse (led.expanded (6.0f * driveGlow));
        }
        g.setColour (juce::Colour (0xff4a1a12).interpolatedWith (hot, driveGlow));
        g.fillEllipse (led);
        g.setColour (juce::Colour (0xff8a8577));
        g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
        g.drawText ("SAT", juce::Rectangle<float> (30.0f, 10.0f).withCentre ({ led.getCentreX(), led.getBottom() + 9.0f }), juce::Justification::centred);
    }

    // Divider lines between the sections, like a printed faceplate.
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    for (auto* c : { (juce::Component*) inputLevel.get(), (juce::Component*) &inMeter })
        if (c != nullptr)
            g.drawVerticalLine (c->getX() - 14, b.getY() + 18.0f, b.getBottom() - 18.0f);
}

void RackUnit::resized()
{
    auto b = getLocalBounds().reduced (56, 14);
    auto left = b.removeFromLeft (300);
    left.removeFromTop (26);
    menu.setBounds (left.removeFromTop (36));
    left.removeFromTop (8);
    auto toggles = left.removeFromBottom (28);
    autoGain.setBounds (toggles.removeFromLeft (130));
    selfNoise.setBounds (toggles);
    description.setBounds (left);

    b.removeFromLeft (28);
    auto meters = b.removeFromRight (340);
    b.removeFromRight (28);
    const int knobW = b.getWidth() / 3;
    if (inputLevel != nullptr)
    {
        inputLevel->setBounds (b.removeFromLeft (knobW).withSizeKeepingCentre (knobW, 150));
        drive->setBounds (b.removeFromLeft (knobW).withSizeKeepingCentre (knobW, 172));
        output->setBounds (b.withSizeKeepingCentre (knobW, 150));
    }

    const auto mh = juce::jmin (meters.getHeight(), 118);
    const auto mw = (meters.getWidth() - 12) / 2;
    inMeter.setBounds (meters.removeFromLeft (mw).withSizeKeepingCentre (mw, mh));
    meters.removeFromLeft (12);
    outMeter.setBounds (meters.withSizeKeepingCentre (mw, mh));
}

//==============================================================================
Editor::Editor (MicPreampEmulatorProcessor& p)
    : AudioProcessorEditor (p), processor (p)
{
    setLookAndFeel (&theme);
    wordmark = juce::Drawable::createFromImageData (BrandData::artinodondark_svg, BrandData::artinodondark_svgSize);
    auto& state = p.state;

    fillMicMenu (source.menu, mpe::sourceMics(), true);
    fillMicMenu (target.menu, mpe::targetMics(), false);
    for (int i = 0; i < (int) mpe::preamps().size(); ++i)
        rack.menu.addItem (utf8 (mpe::preamps()[(size_t) i].name), i + 1);

    source.menu.setTooltip ("The mic you actually recorded with. Its sound is removed first.");
    target.menu.setTooltip ("The mic you want it to sound like: frequency response, capsule, electronics and character.");
    rack.menu.setTooltip ("The mic preamp after the target mic, with its transformers, tubes or op-amps.");

    sourceAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, "sourceMic", source.menu);
    targetAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, "targetMic", target.menu);
    preampAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, "preamp", rack.menu);
    for (auto* menu : { &source.menu, &target.menu, &rack.menu })
        menu->onChange = [this] { updateSelection(); };

    source.knobs.push_back (std::make_unique<Knob> (state, "sourceDistance", "Distance", formatDistance,
        "How far from the mouth or source your mic was. Used to remove its proximity effect."));
    target.knobs.push_back (std::make_unique<Knob> (state, "targetDistance", "Distance", formatDistance,
        "The distance the target mic should sound like. Closer means more bass from proximity effect."));
    target.knobs.push_back (std::make_unique<Knob> (state, "character", "Character", formatPercent,
        "How much of the target mic's tone to apply. 100 % is the modelled mic; above 100 % exaggerates it."));
    for (auto* panelPtr : { &source, &target })
    {
        for (auto& k : panelPtr->knobs)
            panelPtr->addAndMakeVisible (*k);
        content.addAndMakeVisible (*panelPtr);
    }
    content.addAndMakeVisible (curve);

    rack.inputLevel = std::make_unique<Knob> (state, "sourceLevel", "Input level", formatSpl,
        "The sound pressure that would reach 0 dBFS. Sets how hard the mic's own electronics are driven. "
        "Around 110 dB SPL suits a close vocal.", false, true);
    rack.drive = std::make_unique<Knob> (state, "preampGain", "Drive", formatDb,
        "How hard the preamp is driven. Like the real units it stays clean at normal settings; "
        "from about 25 dB the amplifier and transformers start to saturate (the SAT lamp lights up). "
        "Auto gain keeps the level steady, so you hear the colour, not the volume.", false, true);
    rack.output = std::make_unique<Knob> (state, "output", "Output", formatDb, "Output level after the whole chain.", true, true);
    for (auto* k : { rack.inputLevel.get(), rack.drive.get(), rack.output.get() })
    {
        k->slider.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffece6d6));
        rack.addAndMakeVisible (*k);
    }
    rack.selfNoise.setTooltip ("Adds the target mic's own hiss at its real level.");
    noiseAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, "selfNoise", rack.selfNoise);
    rack.autoGain.setTooltip ("Keeps the output as loud as the input, so you can compare with bypass by ear. "
                              "Turn off to hear how the level changes.");
    autoGainAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, "autoGain", rack.autoGain);
    content.addAndMakeVisible (rack);
    addAndMakeVisible (content);

    updateSelection();

    content.setBounds (0, 0, designWidth, designHeight);
    setResizable (true, true);
    setResizeLimits (designWidth * 6 / 10, designHeight * 6 / 10, designWidth * 2, designHeight * 2);
    getConstrainer()->setFixedAspectRatio ((double) designWidth / designHeight);
    setSize (designWidth * 9 / 10, designHeight * 9 / 10);
    startTimerHz (30);
}

Editor::~Editor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void Editor::updateSelection()
{
    if (auto* m = selected (mpe::sourceMics(), source.menu.getSelectedItemIndex()))
    {
        source.description.setText (utf8 (m->description), juce::dontSendNotification);
        source.art.setKind (art::kindFor (utf8 (m->name)));
    }
    if (auto* m = selected (mpe::targetMics(), target.menu.getSelectedItemIndex()))
    {
        target.description.setText (utf8 (m->description), juce::dontSendNotification);
        target.art.setKind (art::kindFor (utf8 (m->name)));
    }
    if (auto* pre = selected (mpe::preamps(), rack.menu.getSelectedItemIndex()))
        rack.description.setText (utf8 (pre->description), juce::dontSendNotification);
    curveKey = 0;
    updateCurve();
}

void Editor::updateCurve()
{
    auto s = processor.readSettings();
    s.outputDb = 0.0;
    const auto key = (juce::int64) s.sourceMic * 1000003 + s.targetMic * 10007 + s.preamp * 101
                     + juce::roundToInt (s.sourceDistanceCm * 10.0) * 7919 + juce::roundToInt (s.targetDistanceCm * 10.0) * 104729
                     + juce::roundToInt (s.character * 100.0) * 15485863LL + 1;
    if (key == curveKey)
        return;
    curveKey = key;

    constexpr double fs = 96000.0;
    std::vector<float> db ((size_t) ToneCurve::points);
    const auto ref = mpe::Engine::linearResponseDb (s, 1000.0, fs);
    for (int i = 0; i < ToneCurve::points; ++i)
        db[(size_t) i] = (float) (mpe::Engine::linearResponseDb (s, ToneCurve::frequencyAt (i), fs) - ref);

    curve.setCurve (std::move (db), source.menu.getText(), target.menu.getText());
}

void Editor::timerCallback()
{
    updateCurve();
    const auto inPeak = processor.inputPeak.exchange (0.0f);
    if (auto* pre = selected (mpe::preamps(), rack.menu.getSelectedItemIndex()))
    {
        // Peak output in dBu: -18 dBFS gives 0 dBu at 10 dB drive (same reference as the engine).
        const auto drive = processor.state.getRawParameterValue ("preampGain")->load();
        const auto peakDbu = juce::Decibels::gainToDecibels (inPeak, -100.0f) + 8.0f + drive;
        const auto glow = juce::jlimit (0.0f, 1.0f, (peakDbu - ((float) pre->maxOutputDbu - 8.0f)) / 10.0f);
        const auto next = glow > rack.driveGlow ? glow : rack.driveGlow * 0.9f;
        if (std::abs (next - rack.driveGlow) > 0.01f)
        {
            rack.driveGlow = next;
            rack.repaint();
        }
    }
    rack.inMeter.push (processor.inputRms.exchange (0.0f), inPeak);
    rack.outMeter.push (processor.outputRms.exchange (0.0f), processor.outputPeak.exchange (0.0f));
}

void Editor::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);
    g.addTransform (content.getTransform());

    // Subtle studio backdrop: light falling from above the target mic.
    const auto tb = target.getBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (colours::accent.withAlpha (0.06f), tb.getCentreX(), 60.0f,
                                             colours::accent.withAlpha (0.0f), tb.getCentreX() - 600.0f, 520.0f, true));
    g.fillRect (0, 0, designWidth, designHeight);

    const auto header = juce::Rectangle<float> (0.0f, 0.0f, (float) designWidth, 64.0f);
    g.setColour (colours::header);
    g.fillRect (header);
    g.setColour (colours::cardEdge);
    g.fillRect (header.withTop (header.getBottom() - 1.0f));

    const auto markArea = juce::Rectangle<float> (26.0f, 22.0f, 168.0f, 20.0f);
    if (wordmark != nullptr)
        wordmark->drawWithin (g, markArea, juce::RectanglePlacement::xLeft | juce::RectanglePlacement::yMid, 1.0f);
    g.setColour (colours::cardEdge.brighter (0.3f));
    g.fillRect (juce::Rectangle<float> (210.0f, 18.0f, 1.0f, 28.0f));

    g.setColour (colours::text);
    g.setFont (juce::FontOptions (19.0f, juce::Font::bold));
    g.drawText ("MIC PREAMP EMULATOR", juce::Rectangle<float> (228.0f, 12.0f, 400.0f, 24.0f), juce::Justification::centredLeft);
    g.setColour (colours::textDim);
    g.setFont (juce::FontOptions (13.0f));
    g.drawText ("Turn the mic you have into the mic you want", juce::Rectangle<float> (228.0f, 35.0f, 400.0f, 16.0f), juce::Justification::centredLeft);
    g.drawText ("v" JucePlugin_VersionString, header.reduced (24.0f, 0.0f), juce::Justification::centredRight);

    // Arrows from your mic into the transform and on to the target.
    for (auto* from : { (juce::Component*) &source, (juce::Component*) &curve })
    {
        const auto r = from->getBounds().toFloat();
        const juce::Point<float> c (r.getRight() + 8.0f, r.getY() + 128.0f);
        juce::Path arrow;
        arrow.startNewSubPath (c.x - 3.0f, c.y - 6.0f);
        arrow.lineTo (c.x + 3.0f, c.y);
        arrow.lineTo (c.x - 3.0f, c.y + 6.0f);
        g.setColour (colours::accent);
        g.strokePath (arrow, { 2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });
    }
}

void Editor::resized()
{
    const auto scale = (float) getWidth() / (float) designWidth;
    content.setTransform (juce::AffineTransform::scale (scale));

    auto b = juce::Rectangle<int> (0, 0, designWidth, designHeight).reduced (20, 0);
    b.removeFromTop (80);
    rack.setBounds (b.removeFromBottom (214).withTrimmedBottom (16));
    b.removeFromBottom (16);

    constexpr int side = 284, gap = 16;
    source.setBounds (b.removeFromLeft (side));
    b.removeFromLeft (gap);
    target.setBounds (b.removeFromRight (side));
    b.removeFromRight (gap);
    curve.setBounds (b);
}
} // namespace mpe::ui
