#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace mpe::ui
{
namespace colours
{
    inline const juce::Colour background { 0xff121418 };
    inline const juce::Colour header     { 0xff0d0f12 };
    inline const juce::Colour card       { 0xff1b1e24 };
    inline const juce::Colour cardEdge   { 0xff2a2e37 };
    inline const juce::Colour control    { 0xff262a32 };
    inline const juce::Colour track      { 0xff30353f };
    inline const juce::Colour text       { 0xffeceef2 };
    inline const juce::Colour textDim    { 0xff8d93a0 };
    inline const juce::Colour accent     { 0xfff2a341 };
    inline const juce::Colour accentSoft { 0xffc98a3a };
    inline const juce::Colour meterLow   { 0xff57c785 };
    inline const juce::Colour meterMid   { 0xfff2c341 };
    inline const juce::Colour meterHigh  { 0xffe5534b };
}

// Flat, dark look: arc knobs, rounded menus and a switch-style toggle.
class Theme final : public juce::LookAndFeel_V4
{
public:
    Theme()
    {
        using namespace colours;
        setColour (juce::ResizableWindow::backgroundColourId, background);
        setColour (juce::Slider::textBoxTextColourId, text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId, accent.withAlpha (0.35f));
        setColour (juce::Slider::rotarySliderFillColourId, accent);
        setColour (juce::Slider::rotarySliderOutlineColourId, track);
        setColour (juce::Label::textColourId, text);
        setColour (juce::Label::textWhenEditingColourId, text);
        setColour (juce::Label::outlineWhenEditingColourId, accent);
        setColour (juce::TextEditor::backgroundColourId, control);
        setColour (juce::TextEditor::textColourId, text);
        setColour (juce::TextEditor::highlightColourId, accent.withAlpha (0.35f));
        setColour (juce::CaretComponent::caretColourId, accent);
        setColour (juce::ComboBox::backgroundColourId, control);
        setColour (juce::ComboBox::outlineColourId, cardEdge);
        setColour (juce::ComboBox::textColourId, text);
        setColour (juce::ComboBox::arrowColourId, accent);
        setColour (juce::ComboBox::focusedOutlineColourId, accent);
        setColour (juce::PopupMenu::backgroundColourId, card);
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::PopupMenu::headerTextColourId, accent);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha (0.22f));
        setColour (juce::PopupMenu::highlightedTextColourId, text);
        setColour (juce::TooltipWindow::backgroundColourId, header);
        setColour (juce::TooltipWindow::textColourId, text);
        setColour (juce::TooltipWindow::outlineColourId, cardEdge);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                           float startAngle, float endAngle, juce::Slider& slider) override
    {
        using namespace colours;
        const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
        const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
        const auto centre = bounds.getCentre();
        const auto lineW = juce::jmax (3.0f, radius * 0.13f);
        const auto arcR = radius - lineW * 0.5f;
        const auto angle = startAngle + pos * (endAngle - startAngle);
        const bool enabled = slider.isEnabled();

        juce::Path trackArc;
        trackArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (track);
        g.strokePath (trackArc, { lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });

        // Bipolar parameters (for example Output) fill from the centre.
        const bool bipolar = slider.getProperties().getWithDefault ("bipolar", false);
        const auto fromAngle = bipolar ? startAngle + 0.5f * (endAngle - startAngle) : startAngle;
        if (std::abs (angle - fromAngle) > 0.001f)
        {
            juce::Path valueArc;
            valueArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f,
                                    juce::jmin (fromAngle, angle), juce::jmax (fromAngle, angle), true);
            g.setColour (enabled ? accent : textDim);
            g.strokePath (valueArc, { lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });
        }

        const auto knobR = arcR - lineW * 1.6f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff343944), centre.x, centre.y - knobR,
                                                 juce::Colour (0xff20232a), centre.x, centre.y + knobR, false));
        g.fillEllipse (juce::Rectangle<float> (knobR * 2.0f, knobR * 2.0f).withCentre (centre));
        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.drawEllipse (juce::Rectangle<float> (knobR * 2.0f, knobR * 2.0f).withCentre (centre), 1.0f);

        const auto tip = centre.getPointOnCircumference (knobR * 0.78f, angle);
        const auto base = centre.getPointOnCircumference (knobR * 0.30f, angle);
        g.setColour (enabled ? text : textDim);
        g.drawLine ({ base, tip }, juce::jmax (2.0f, lineW * 0.6f));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool) override
    {
        using namespace colours;
        const auto b = button.getLocalBounds().toFloat();
        const auto h = juce::jmin (22.0f, b.getHeight());
        const auto sw = juce::Rectangle<float> (h * 1.8f, h).withCentre ({ b.getX() + h * 0.9f + 2.0f, b.getCentreY() });
        const bool on = button.getToggleState();

        g.setColour (on ? accent : track.brighter (highlighted ? 0.15f : 0.0f));
        g.fillRoundedRectangle (sw, h / 2.0f);
        const auto dot = juce::Rectangle<float> (h - 6.0f, h - 6.0f)
                             .withCentre ({ on ? sw.getRight() - h / 2.0f : sw.getX() + h / 2.0f, sw.getCentreY() });
        g.setColour (on ? colours::header : text);
        g.fillEllipse (dot);

        g.setColour (text);
        g.setFont (juce::FontOptions (14.0f));
        g.drawText (button.getButtonText(), b.withLeft (sw.getRight() + 10.0f), juce::Justification::centredLeft);
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box) override
    {
        using namespace colours;
        const auto b = juce::Rectangle<int> (width, height).toFloat().reduced (0.5f);
        g.setColour (control.brighter (box.isMouseOver (true) ? 0.06f : 0.0f));
        g.fillRoundedRectangle (b, 8.0f);
        g.setColour (box.hasKeyboardFocus (true) ? accent : cardEdge);
        g.drawRoundedRectangle (b, 8.0f, 1.0f);

        const auto cx = (float) width - 18.0f;
        const auto cy = (float) height / 2.0f;
        juce::Path arrow;
        arrow.startNewSubPath (cx - 5.0f, cy - 2.5f);
        arrow.lineTo (cx, cy + 2.5f);
        arrow.lineTo (cx + 5.0f, cy - 2.5f);
        g.setColour (accent);
        g.strokePath (arrow, { 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::FontOptions (16.0f, juce::Font::bold); }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (12, 1, box.getWidth() - 40, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    juce::Font getPopupMenuFont() override { return juce::FontOptions (15.0f); }

    void drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name) override
    {
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.setColour (colours::accent);
        g.drawFittedText (name.toUpperCase(), area.reduced (12, 0), juce::Justification::bottomLeft, 1);
    }

    juce::Label* createSliderTextBox (juce::Slider& slider) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (slider);
        l->setFont (juce::FontOptions (14.0f));
        l->setJustificationType (juce::Justification::centred);
        return l;
    }
};
} // namespace mpe::ui
