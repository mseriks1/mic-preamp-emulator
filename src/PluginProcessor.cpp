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
        std::make_unique<AudioParameterFloat>  (ids::sourceDistance, "Source distance", distanceRange(), 10.0f, cm),
        std::make_unique<AudioParameterChoice> (ids::targetMic, "Target mic", namesOf (mpe::targetMics()), 1),
        std::make_unique<AudioParameterFloat>  (ids::targetDistance, "Target distance", distanceRange(), 20.0f, cm),
        // Lydtrykket ved mikrofonen som 0 dBFS svarer til. Høyere = mikrofonens elektronikk drives hardere.
        std::make_unique<AudioParameterFloat>  (ids::sourceLevel, "Source level", NormalisableRange<float> { 90.0f, 140.0f, 0.5f }, 110.0f,
                                                AudioParameterFloatAttributes().withLabel ("dB SPL at 0 dBFS")),
        std::make_unique<AudioParameterBool>   (ids::selfNoise, "Self-noise", false),
        // Hvor tydelig mikrofonens og preampens karakter legges på (EQ, harmoniske, dynamikk).
        std::make_unique<AudioParameterFloat>  (ids::character, "Character", NormalisableRange<float> { 0.0f, 200.0f, 1.0f }, 100.0f,
                                                AudioParameterFloatAttributes().withLabel ("%")),
        std::make_unique<AudioParameterChoice> (ids::preamp, "Preamp", namesOf (mpe::preamps()), 1),
        std::make_unique<AudioParameterFloat>  (ids::preampGain, "Preamp gain", NormalisableRange<float> { 0.0f, 30.0f, 0.1f }, 10.0f, db),
        std::make_unique<AudioParameterFloat>  (ids::output, "Output", NormalisableRange<float> { -24.0f, 12.0f, 0.1f }, 0.0f, db),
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

    engine.setSettings (readSettings());

    auto storeMax = [] (std::atomic<float>& peak, float v)
    {
        auto prev = peak.load();
        while (v > prev && ! peak.compare_exchange_weak (prev, v)) {}
    };
    const int n = buffer.getNumSamples();
    storeMax (inputPeak, buffer.getMagnitude (0, n));

    juce::dsp::AudioBlock<float> block (buffer);
    engine.process (block);

    storeMax (outputPeak, buffer.getMagnitude (0, n));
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
