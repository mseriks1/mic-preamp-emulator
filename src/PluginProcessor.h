#pragma once

#include "dsp/Engine.h"

#include <juce_audio_processors/juce_audio_processors.h>

#include <atomic>

class MicPreampEmulatorProcessor final : public juce::AudioProcessor
{
public:
    MicPreampEmulatorProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState state;

    // Peak levels since the editor last read them (for the meters).
    std::atomic<float> inputPeak { 0.0f }, outputPeak { 0.0f };
    // Largest block RMS since the editor last read them (for the VU meters).
    std::atomic<float> inputRms { 0.0f }, outputRms { 0.0f };

    mpe::Settings readSettings() const;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    static float meanSquare (const juce::AudioBuffer<float>& b)
    {
        double sum = 0.0;
        for (int c = 0; c < b.getNumChannels(); ++c)
        {
            const auto* d = b.getReadPointer (c);
            for (int i = 0; i < b.getNumSamples(); ++i)
                sum += (double) d[i] * d[i];
        }
        const auto count = b.getNumChannels() * b.getNumSamples();
        return count > 0 ? (float) (sum / count) : 0.0f;
    }

    // Keeps the output as loud as the input, so bypass comparisons are fair and
    // a choice is judged on tone rather than level. Slow (about 3 s) and limited to +-12 dB.
    struct LevelMatch
    {
        void prepare (double sampleRate)
        {
            fs = sampleRate;
            inPow = outPow = 0.0;
            gain.reset (sampleRate, 0.3);
            gain.setCurrentAndTargetValue (1.0f);
        }

        void update (float in, float out, int numSamples, bool enabled)
        {
            const double a = std::exp (-(double) numSamples / (3.0 * fs));
            // Only learn while there is signal, so pauses do not pull the gain around.
            if (in > 1.0e-7f)
            {
                inPow = a * inPow + (1.0 - a) * in;
                outPow = a * outPow + (1.0 - a) * out;
            }
            float target = 1.0f;
            if (enabled && inPow > 1.0e-9 && outPow > 1.0e-9)
                target = (float) juce::jlimit (0.25, 4.0, std::sqrt (inPow / outPow));
            gain.setTargetValue (target);
        }

        float nextGain() { return gain.getNextValue(); }

        double fs = 48000.0, inPow = 0.0, outPow = 0.0;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> gain { 1.0f };
    };

    LevelMatch levelMatch;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> outputGain { 1.0f };

    mpe::Engine engine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MicPreampEmulatorProcessor)
};
