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
    juce::String formatSpl (double spl) { return juce::String (spl, 1) + " dB SPL"; }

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
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& titleText,
            std::function<juce::String (double)> format, const juce::String& tooltip, bool bipolar)
{
    title.setText (titleText.toUpperCase(), juce::dontSendNotification);
    title.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    title.setColour (juce::Label::textColourId, colours::textDim);
    title.setJustificationType (juce::Justification::centred);
    title.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (title);

    slider.getProperties().set ("bipolar", bipolar);
    slider.setTooltip (tooltip);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 110, 20);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setVelocityBasedMode (false);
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
void Meter::setLevel (float linearPeak)
{
    const auto db = juce::Decibels::gainToDecibels (linearPeak, -100.0f);
    levelDb = db > levelDb ? db : juce::jmax (db, levelDb - 1.5f); // about 45 dB/s fall at 30 Hz
    if (db >= holdDb) { holdDb = db; holdFrames = 45; }
    else if (--holdFrames <= 0) holdDb = juce::jmax (-100.0f, holdDb - 1.5f);
    repaint();
}

void Meter::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.setColour (colours::textDim);
    g.drawText (label, b.removeFromLeft (34.0f), juce::Justification::centredLeft);

    const auto readout = b.removeFromRight (58.0f);
    const auto bar = b.withSizeKeepingCentre (b.getWidth(), 8.0f);
    g.setColour (colours::track);
    g.fillRoundedRectangle (bar, 4.0f);

    constexpr float floorDb = -60.0f;
    auto toX = [&] (float db) { return bar.getX() + bar.getWidth() * juce::jlimit (0.0f, 1.0f, (db - floorDb) / -floorDb); };

    const auto x = toX (levelDb);
    if (x > bar.getX())
    {
        juce::ColourGradient grad (colours::meterLow, toX (-60.0f), 0.0f, colours::meterHigh, toX (0.0f), 0.0f, false);
        grad.addColour ((toX (-12.0f) - bar.getX()) / bar.getWidth(), colours::meterLow);
        grad.addColour ((toX (-3.0f) - bar.getX()) / bar.getWidth(), colours::meterMid);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (bar.withRight (x), 4.0f);
    }
    if (holdDb > floorDb)
    {
        g.setColour (holdDb > -0.1f ? colours::meterHigh : colours::text);
        g.fillRect (juce::Rectangle<float> (2.0f, bar.getHeight() + 4.0f).withCentre ({ toX (holdDb), bar.getCentreY() }));
    }

    g.setColour (holdDb > -0.1f ? colours::meterHigh : colours::text);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText (holdDb > -99.0f ? juce::String (holdDb, 1) + " dB" : juce::String ("-inf"), readout,
                juce::Justification::centredRight);
}

//==============================================================================
Card::Card (int stepNumber, juce::String titleText, juce::String subtitleText)
    : step (stepNumber), title (std::move (titleText)), subtitle (std::move (subtitleText))
{
    addAndMakeVisible (menu);
    description.setFont (juce::FontOptions (14.0f));
    description.setColour (juce::Label::textColourId, colours::textDim);
    description.setJustificationType (juce::Justification::topLeft);
    description.setMinimumHorizontalScale (1.0f);
    addAndMakeVisible (description);
}

void Card::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (colours::card);
    g.fillRoundedRectangle (b, 14.0f);
    g.setColour (colours::cardEdge);
    g.drawRoundedRectangle (b, 14.0f, 1.0f);

    const auto badge = juce::Rectangle<float> (26.0f, 26.0f).withPosition (18.0f, 18.0f);
    g.setColour (colours::accent);
    g.fillEllipse (badge);
    g.setColour (colours::header);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText (juce::String (step), badge, juce::Justification::centred);

    g.setColour (colours::text);
    g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
    g.drawText (title.toUpperCase(), juce::Rectangle<float> (54.0f, 14.0f, b.getWidth() - 64.0f, 20.0f),
                juce::Justification::centredLeft);
    g.setColour (colours::textDim);
    g.setFont (juce::FontOptions (13.0f));
    g.drawText (subtitle, juce::Rectangle<float> (54.0f, 33.0f, b.getWidth() - 64.0f, 16.0f),
                juce::Justification::centredLeft);
}

void Card::resized()
{
    auto b = getLocalBounds().reduced (18);
    b.removeFromTop (44);
    menu.setBounds (b.removeFromTop (40));
    b.removeFromTop (14);
    description.setBounds (b.removeFromTop (58));
    b.removeFromTop (6);

    if (knobs.empty())
        return;
    auto row = b.removeFromTop (juce::jmin (b.getHeight(), 150));
    const int w = row.getWidth() / (int) knobs.size();
    for (auto& k : knobs)
        k->setBounds (row.removeFromLeft (w).withSizeKeepingCentre (juce::jmin (w, 130), row.getHeight()));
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
        preamp.menu.addItem (utf8 (mpe::preamps()[(size_t) i].name), i + 1);

    source.menu.setTooltip ("The mic you actually recorded with. Its sound is removed first.");
    target.menu.setTooltip ("The mic you want it to sound like: frequency response, capsule, electronics and character.");
    preamp.menu.setTooltip ("The mic preamp after the target mic, with its transformers, tubes or op-amps.");

    sourceAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, "sourceMic", source.menu);
    targetAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, "targetMic", target.menu);
    preampAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, "preamp", preamp.menu);
    for (auto* menu : { &source.menu, &target.menu, &preamp.menu })
        menu->onChange = [this] { updateDescriptions(); };

    source.knobs.push_back (std::make_unique<Knob> (state, "sourceDistance", "Distance", formatDistance,
        "How far from the mouth or source your mic was. Used to remove its proximity effect."));
    target.knobs.push_back (std::make_unique<Knob> (state, "targetDistance", "Distance", formatDistance,
        "The distance the target mic should sound like. Closer means more bass from proximity effect."));
    target.knobs.push_back (std::make_unique<Knob> (state, "character", "Character", formatPercent,
        "How much of the target mic's tone to apply. 100 % is the modelled mic; above 100 % exaggerates it."));
    preamp.knobs.push_back (std::make_unique<Knob> (state, "preampGain", "Drive", formatDb,
        "How hard the preamp is driven. Higher settings bring out its harmonics and saturation."));

    for (auto* card : { &source, &target, &preamp })
    {
        for (auto& k : card->knobs)
            card->addAndMakeVisible (*k);
        content.addAndMakeVisible (*card);
    }

    inputLevel = std::make_unique<Knob> (state, "sourceLevel", "Input calibration", formatSpl,
        "The sound pressure that would reach 0 dBFS. Sets how hard the mic's own electronics are driven. "
        "Around 110 dB SPL suits a close vocal.");
    output = std::make_unique<Knob> (state, "output", "Output", formatDb, "Output level after the whole chain.", true);
    selfNoise.setTooltip ("Adds the target mic's own hiss at its real level.");
    noiseAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, "selfNoise", selfNoise);

    footerHint.setText ("Double-click a knob to reset it. Hover over a control for help.", juce::dontSendNotification);
    footerHint.setFont (juce::FontOptions (13.0f));
    footerHint.setColour (juce::Label::textColourId, colours::textDim);

    for (juce::Component* c : { (juce::Component*) inputLevel.get(), (juce::Component*) output.get(),
                                (juce::Component*) &selfNoise, (juce::Component*) &footerHint,
                                (juce::Component*) &inMeter, (juce::Component*) &outMeter })
        footer.addAndMakeVisible (c);
    content.addAndMakeVisible (footer);
    addAndMakeVisible (content);

    updateDescriptions();

    content.setBounds (0, 0, designWidth, designHeight);
    setResizable (true, true);
    setResizeLimits (designWidth * 7 / 10, designHeight * 7 / 10, designWidth * 2, designHeight * 2);
    getConstrainer()->setFixedAspectRatio ((double) designWidth / designHeight);
    setSize (designWidth, designHeight);
    startTimerHz (30);
}

Editor::~Editor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void Editor::updateDescriptions()
{
    auto describe = [] (const auto& list, int index)
    {
        return juce::isPositiveAndBelow (index, (int) list.size()) ? utf8 (list[(size_t) index].description) : juce::String();
    };
    source.description.setText (describe (mpe::sourceMics(), source.menu.getSelectedItemIndex()), juce::dontSendNotification);
    target.description.setText (describe (mpe::targetMics(), target.menu.getSelectedItemIndex()), juce::dontSendNotification);
    preamp.description.setText (describe (mpe::preamps(), preamp.menu.getSelectedItemIndex()), juce::dontSendNotification);
}

void Editor::timerCallback()
{
    inMeter.setLevel (processor.inputPeak.exchange (0.0f));
    outMeter.setLevel (processor.outputPeak.exchange (0.0f));
}

void Editor::paint (juce::Graphics& g)
{
    g.fillAll (colours::background);
    g.addTransform (content.getTransform());

    const auto header = juce::Rectangle<float> (0.0f, 0.0f, (float) designWidth, 64.0f);
    g.setColour (colours::header);
    g.fillRect (header);
    g.setColour (colours::cardEdge);
    g.fillRect (header.withTop (header.getBottom() - 1.0f));

    // ARTINOD wordmark, a thin divider, then the product name.
    const auto markArea = juce::Rectangle<float> (24.0f, 22.0f, 168.0f, 20.0f);
    if (wordmark != nullptr)
        wordmark->drawWithin (g, markArea, juce::RectanglePlacement::xLeft | juce::RectanglePlacement::yMid, 1.0f);
    g.setColour (colours::cardEdge.brighter (0.3f));
    g.fillRect (juce::Rectangle<float> (208.0f, 18.0f, 1.0f, 28.0f));

    g.setColour (colours::text);
    g.setFont (juce::FontOptions (19.0f, juce::Font::bold));
    g.drawText ("MIC PREAMP EMULATOR", juce::Rectangle<float> (226.0f, 12.0f, 400.0f, 24.0f), juce::Justification::centredLeft);
    g.setColour (colours::textDim);
    g.setFont (juce::FontOptions (13.0f));
    g.drawText ("Mic and preamp modelling", juce::Rectangle<float> (226.0f, 35.0f, 400.0f, 16.0f), juce::Justification::centredLeft);
    g.drawText ("v" JucePlugin_VersionString, header.reduced (20.0f, 0.0f), juce::Justification::centredRight);

    // Arrows between the cards show the signal flow.
    for (auto* card : { &source, &target })
    {
        const auto r = card->getBounds().toFloat();
        const juce::Point<float> c (r.getRight() + 10.0f, r.getY() + 38.0f);
        juce::Path arrow;
        arrow.startNewSubPath (c.x - 4.0f, c.y - 6.0f);
        arrow.lineTo (c.x + 3.0f, c.y);
        arrow.lineTo (c.x - 4.0f, c.y + 6.0f);
        g.setColour (colours::accent);
        g.strokePath (arrow, { 2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded });
    }

    const auto f = footer.getBounds().toFloat().reduced (0.5f);
    g.setColour (colours::card);
    g.fillRoundedRectangle (f, 14.0f);
    g.setColour (colours::cardEdge);
    g.drawRoundedRectangle (f, 14.0f, 1.0f);
}

void Editor::resized()
{
    const auto scale = (float) getWidth() / (float) designWidth;
    content.setTransform (juce::AffineTransform::scale (scale));

    auto b = juce::Rectangle<int> (0, 0, designWidth, designHeight).reduced (20);
    b.removeFromTop (64);
    b.removeFromTop (4);

    footer.setBounds (b.removeFromBottom (150));
    b.removeFromBottom (20);

    constexpr int gap = 20;
    const int w = (b.getWidth() - 2 * gap) / 3;
    source.setBounds (b.removeFromLeft (w));
    b.removeFromLeft (gap);
    target.setBounds (b.removeFromLeft (w));
    b.removeFromLeft (gap);
    preamp.setBounds (b);

    auto f = footer.getLocalBounds().reduced (18, 12);
    inputLevel->setBounds (f.removeFromLeft (140));
    f.removeFromLeft (16);
    auto mid = f.removeFromLeft (300);
    selfNoise.setBounds (mid.removeFromTop (mid.getHeight() / 2).withTrimmedTop (22).withHeight (30));
    footerHint.setBounds (mid.withTrimmedTop (8).withHeight (40));
    output->setBounds (f.removeFromRight (120));
    f.removeFromRight (20);
    auto meters = f.withSizeKeepingCentre (f.getWidth(), 56);
    inMeter.setBounds (meters.removeFromTop (24));
    meters.removeFromTop (8);
    outMeter.setBounds (meters.removeFromTop (24));
}
} // namespace mpe::ui
