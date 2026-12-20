#pragma once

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
          std::function<juce::String (double)> format, const juce::String& tooltip, bool bipolar = false);

    void resized() override;

private:
    juce::Label title;
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// Horizontal peak meter with hold.
class Meter final : public juce::Component
{
public:
    explicit Meter (juce::String name) : label (std::move (name)) {}
    void setLevel (float linearPeak);
    void paint (juce::Graphics&) override;

private:
    juce::String label;
    float levelDb = -100.0f, holdDb = -100.0f;
    int holdFrames = 0;
};

// One step in the chain: number, title, menu, knobs and a description.
class Card final : public juce::Component
{
public:
    Card (int step, juce::String title, juce::String subtitle);

    void paint (juce::Graphics&) override;
    void resized() override;

    juce::ComboBox menu;
    juce::Label description;
    std::vector<std::unique_ptr<Knob>> knobs;

private:
    int step;
    juce::String title, subtitle;
};

class Editor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (MicPreampEmulatorProcessor&);
    ~Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int designWidth = 1000, designHeight = 620;

private:
    void timerCallback() override;
    void updateDescriptions();

    MicPreampEmulatorProcessor& processor;
    Theme theme;
    std::unique_ptr<juce::Drawable> wordmark;
    juce::TooltipWindow tooltips { this, 600 };

    juce::Component content; // laid out at design size, scaled to the window
    Card source { 1, "Your mic", "What you recorded with" };
    Card target { 2, "Target mic", "What it should sound like" };
    Card preamp { 3, "Preamp", "The mic amplifier after it" };

    juce::Component footer;
    std::unique_ptr<Knob> inputLevel, output;
    juce::ToggleButton selfNoise { "Self-noise" };
    juce::Label footerHint;
    Meter inMeter { "IN" }, outMeter { "OUT" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> sourceAtt, targetAtt, preampAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> noiseAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Editor)
};
} // namespace mpe::ui
