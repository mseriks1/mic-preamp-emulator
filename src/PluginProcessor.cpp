#include "PluginProcessor.h"
#include "ui/PluginEditor.h"

namespace ids
{
    static const juce::ParameterID sourceMic      { "sourceMic", 1 };
    static const juce::ParameterID sourceDistance { "sourceDistance", 1 };
    static const juce::ParameterID targetMic      { "targetMic", 1 };
    static const juce::ParameterID targetDistance { "targetDistance", 1 };
    static const juce::ParameterID sourceLevel    { "sourceLevel", 1 };
    static const juce::ParameterID selfNoise      { "selfNoise", 1 };
    static const juce::ParameterID character      { "character", 1 };
    static const juce::ParameterID preamp         { "preamp", 1 };
    static const juce::ParameterID preampGain     { "preampGain", 1 };
    static const juce::ParameterID output         { "output", 1 };
    static const juce::ParameterID autoGain       { "autoGain", 1 };
}

namespace
{
    template <typename Profiles>
    juce::StringArray namesOf (const Profiles& list)
    {
        juce::StringArray names;
        for (const auto& p : list)
            names.add (juce::String::fromUTF8 (p.name.data(), (int) p.name.size()));
        return names;
    }

    juce::NormalisableRange<float> distanceRange()
    {
        juce::NormalisableRange<float> r { 2.0f, 100.0f, 0.5f };
        r.setSkewForCentre (15.0f);
        return r;
    }
}

MicPreampEmulatorProcessor::MicPreampEmulatorProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "STATE", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout MicPreampEmulatorProcessor::createLayout()
{
    using namespace juce;
    const auto cm = AudioParameterFloatAttributes().withLabel ("cm");
    const auto db = AudioParameterFloatAttributes().withLabel ("dB");

    return {
        std::make_unique<AudioParameterChoice> (ids::sourceMic, "Source mic", namesOf (mpe::sourceMics()), 0),
        std::make_unique<AudioParameterFloat>  (ids::sourceDistance, "Source distance", distanceRange(), 15.0f, cm),
        std::make_unique<AudioParameterChoice> (ids::targetMic, "Target mic", namesOf (mpe::targetMics()), 1),
        std::make_unique<AudioParameterFloat>  (ids::targetDistance, "Target distance", distanceRange(), 15.0f, cm),
        // Lydtrykket ved mikrofonen som 0 dBFS svarer til. Høyere = mikrofonens elektronikk drives hardere.
        std::make_unique<AudioParameterFloat>  (ids::sourceLevel, "Source level", NormalisableRange<float> { 90.0f, 140.0f, 0.5f }, 110.0f,
                                                AudioParameterFloatAttributes().withLabel ("dB SPL at 0 dBFS")),
        std::make_unique<AudioParameterBool>   (ids::selfNoise, "Self-noise", false),
        // Hvor tydelig mikrofonens og preampens karakter legges på (EQ, harmoniske, dynamikk).
        std::make_unique<AudioParameterFloat>  (ids::character, "Character", NormalisableRange<float> { 0.0f, 200.0f, 1.0f }, 100.0f,
                                                AudioParameterFloatAttributes().withLabel ("%")),
        std::make_unique<AudioParameterChoice> (ids::preamp, "Preamp", namesOf (mpe::preamps()), 1),
        std::make_unique<AudioParameterFloat>  (ids::preampGain, "Preamp gain", NormalisableRange<float> { 0.0f, 40.0f, 0.1f }, 10.0f, db),
        std::make_unique<AudioParameterFloat>  (ids::output, "Output", NormalisableRange<float> { -24.0f, 12.0f, 0.1f }, 0.0f, db),
        std::make_unique<AudioParameterBool>   (ids::autoGain, "Auto gain", true),
    };
}

mpe::Settings MicPreampEmulatorProcessor::readSettings() const
{
    auto get = [this] (const juce::ParameterID& id)
    {
        return (double) state.getRawParameterValue (id.getParamID())->load();
    };

    mpe::Settings s;
    s.sourceMic        = (int) get (ids::sourceMic);
    s.sourceDistanceCm = get (ids::sourceDistance);
    s.targetMic        = (int) get (ids::targetMic);
    s.targetDistanceCm = get (ids::targetDistance);
    s.sourceSplDb      = get (ids::sourceLevel);
    s.selfNoise        = get (ids::selfNoise) > 0.5;
    s.character        = get (ids::character) / 100.0;
    s.preamp           = (int) get (ids::preamp);
    s.preampGainDb     = get (ids::preampGain);
    s.outputDb         = get (ids::output);
    return s;
}

void MicPreampEmulatorProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int channels = juce::jmax (getTotalNumInputChannels(), getTotalNumOutputChannels());
    engine.setSettings (readSettings());
    engine.prepare (sampleRate, samplesPerBlock, channels);
    setLatencySamples (juce::roundToInt (engine.getLatencySamples()));

    levelMatch.prepare (sampleRate);
    outputGain.reset (sampleRate, 0.02);
    outputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain ((float) readSettings().outputDb));
}

bool MicPreampEmulatorProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void MicPreampEmulatorProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (auto i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    // The engine runs at unity output; auto gain and the Output knob are applied here,
    // so the level match never undoes the Output setting.
    auto settings = readSettings();
    outputGain.setTargetValue (juce::Decibels::decibelsToGain ((float) settings.outputDb));
    settings.outputDb = 0.0;
    engine.setSettings (settings);

    auto storeMax = [] (std::atomic<float>& peak, float v)
    {
        auto prev = peak.load();
        while (v > prev && ! peak.compare_exchange_weak (prev, v)) {}
    };
    const int n = buffer.getNumSamples();
    auto rms = [&buffer, n]
    {
        float sum = 0.0f;
        for (int c = 0; c < buffer.getNumChannels(); ++c)
            sum += buffer.getRMSLevel (c, 0, n);
        return buffer.getNumChannels() > 0 ? sum / (float) buffer.getNumChannels() : 0.0f;
    };
    storeMax (inputPeak, buffer.getMagnitude (0, n));
    storeMax (inputRms, rms());

    const auto inPower = meanSquare (buffer);
    juce::dsp::AudioBlock<float> block (buffer);
    engine.process (block);
    levelMatch.update (inPower, meanSquare (buffer), n, state.getRawParameterValue (ids::autoGain.getParamID())->load() > 0.5f);

    for (int i = 0; i < n; ++i)
    {
        const float g = outputGain.getNextValue() * levelMatch.nextGain();
        for (int c = 0; c < buffer.getNumChannels(); ++c)
            buffer.getWritePointer (c)[i] *= g;
    }

    storeMax (outputPeak, buffer.getMagnitude (0, n));
    storeMax (outputRms, rms());
}

juce::AudioProcessorEditor* MicPreampEmulatorProcessor::createEditor()
{
    return new mpe::ui::Editor (*this);
}

void MicPreampEmulatorProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void MicPreampEmulatorProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MicPreampEmulatorProcessor();
}
