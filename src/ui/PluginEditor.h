#pragma once

#include "Faceplates.h"
#include "MicModels.h"
#include "Theme.h"

#include <juce_audio_processors/juce_audio_processors.h>

class MicPreampEmulatorProcessor;

namespace mpe::ui
{
// Knob with a name above and its value below.
class Knob final : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& title,
          std::function<juce::String (double)> format, const juce::String& tooltip,
          bool bipolar = false, bool metal = false);

    void resized() override;

    juce::Label title;
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// The selected mic, drawn.
class MicArt final : public juce::Component
{
public:
    explicit MicArt (bool litWhenShown) : lit (litWhenShown) { setInterceptsMouseClicks (false, false); }
    void setModel (const juce::String& n) { if (n != name) { name = n; repaint(); } }
    void paint (juce::Graphics& g) override { models::drawMicByName (g, getLocalBounds().toFloat(), name, lit, colours::accent); }

private:
    juce::String name;
    bool lit;
};

// A mic column: heading, drawing, menu, description and knobs.
class MicPanel final : public juce::Component
{
public:
    MicPanel (juce::String heading, juce::String subheading, bool isTarget);

    void paint (juce::Graphics&) override;
    void resized() override;

    juce::ComboBox menu;
    juce::Label description;
    MicArt art;
    std::vector<std::unique_ptr<Knob>> knobs;

private:
    juce::String heading, subheading;
    bool isTarget;
};

// How the tone changes from your mic to the target mic.
class ToneCurve final : public juce::Component
{
public:
    void setCurve (std::vector<float> db, juce::String from, juce::String to);
    void paint (juce::Graphics&) override;

    static constexpr int points = 160;
    static double frequencyAt (int i) { return 20.0 * std::pow (1000.0, (double) i / (points - 1)); }

private:
    std::vector<float> curve;
    juce::String fromName, toName;
};

// Analogue VU meter: cream face, printed scale, needle with VU ballistics.
class VuMeter final : public juce::Component
{
public:
    explicit VuMeter (juce::String name) : label (std::move (name)) {}
    void push (float rms, float peak);
    void paint (juce::Graphics&) override;
    void setStyle (face::Vu s) { style = s; repaint(); }

private:
    juce::String label;
    face::Vu style = face::Vu::Cream;
    float vu = -40.0f;   // 0 VU = -18 dBFS RMS
    float peakHold = 0.0f;
    int peakFrames = 0;
};

// The preamp as a 19-inch rack unit.
class RackUnit final : public juce::Component
{
public:
    RackUnit();
    void paint (juce::Graphics&) override;
    void resized() override;

    juce::ComboBox menu;
    juce::Label description;
    juce::ToggleButton selfNoise { "Mic self-noise" }, autoGain { "Auto gain" };
    std::unique_ptr<Knob> inputLevel, drive, output;
    VuMeter inMeter { "IN" }, outMeter { "OUT" };
    float driveGlow = 0.0f; // 0..1, how close the peaks are to the preamp's maximum output

    void setStyle (const face::Style&);
    face::Style style;
};

class Editor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (MicPreampEmulatorProcessor&);
    ~Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int designWidth = 1120, designHeight = 730;

private:
    void timerCallback() override;
    void updateSelection();
    void updateCurve();

    MicPreampEmulatorProcessor& processor;
    Theme theme;
    juce::TooltipWindow tooltips { this, 600 };
    std::unique_ptr<juce::Drawable> wordmark;

    juce::Component content; // laid out at design size, scaled to the window
    MicPanel source { "Your mic", "What you recorded with", false };
    MicPanel target { "Target mic", "What it should sound like", true };
    ToneCurve curve;
    RackUnit rack;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> sourceAtt, targetAtt, preampAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> noiseAtt, autoGainAtt;
    juce::int64 curveKey = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Editor)
};
} // namespace mpe::ui
