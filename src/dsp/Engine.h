#pragma once

#include "Biquad.h"
#include "Profiles.h"
#include "Proximity.h"
#include "Saturation.h"

#include <juce_dsp/juce_dsp.h>

#include <array>
#include <vector>

namespace mpe
{

struct Settings
{
    int sourceMic = 0;               // indeks i sourceMics()
    double sourceDistanceCm = 10.0;
    int targetMic = 0;               // indeks i targetMics()
    double targetDistanceCm = 20.0;
    double micDrive = 0.3;           // 0..1, rør/FET-trinn i målmikrofonen
    int preamp = 0;                  // indeks i preamps()
    double preampGainDb = 10.0;      // hvor hardt preampen drives
    double outputDb = 0.0;
    double maxInverseBoostDb = 6.0;  // tak på løft i de-emuleringen

    bool operator== (const Settings&) const = default;
};

// Kaskade av biquads for alle kanaler.
class FilterChain
{
public:
    static constexpr size_t maxBands = 16;

    void prepare (int numChannels)
    {
        filters.assign (static_cast<size_t> (numChannels), {});
        reset();
    }

    void reset()
    {
        for (auto& ch : filters)
            for (auto& f : ch)
                f.reset();
    }

    void setBands (const std::vector<EqBand>& bands, double sampleRate)
    {
        const size_t n = std::min (bands.size(), maxBands);
        for (auto& ch : filters)
        {
            for (size_t i = 0; i < n; ++i)
            {
                if (i >= numActive)
                    ch[i].reset();
                ch[i].setCoeffs (BiquadCoeffs::make (bands[i], sampleRate));
            }
        }
        numActive = n;
    }

    void process (juce::dsp::AudioBlock<float>& block) noexcept
    {
        if (numActive == 0)
            return;

        const auto chans = std::min (block.getNumChannels(), filters.size());
        for (size_t c = 0; c < chans; ++c)
        {
            auto* data = block.getChannelPointer (c);
            auto& ch = filters[c];
            for (size_t s = 0; s < block.getNumSamples(); ++s)
            {
                float x = data[s];
                for (size_t i = 0; i < numActive; ++i)
                    x = ch[i].process (x);
                data[s] = x;
            }
        }
    }

private:
    std::vector<std::array<Biquad, maxBands>> filters;
    size_t numActive = 0;
};

// Hele signalkjeden:
//   kildemikrofon ut -> nærhet -> målmikrofon inn -> mikrofonens rørtrinn
//   -> preamp (inngangsfilter, metning, utgangsfilter) -> utgangsnivå
class Engine
{
public:
    static constexpr double dcBlockHz = 8.0;

    void prepare (double newSampleRate, int maxBlockSize, int numChannels)
    {
        sampleRate = newSampleRate;
        channels = numChannels;

        linear.prepare (numChannels);
        micDcBlock.prepare (numChannels);
        preFilter.prepare (numChannels);
        postFilter.prepare (numChannels);

        // 2x for mikrofonens rørtrinn, 4x for preampen.
        micOversampling = std::make_unique<juce::dsp::Oversampling<float>> (
            static_cast<size_t> (numChannels), 1,
            juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
        preOversampling = std::make_unique<juce::dsp::Oversampling<float>> (
            static_cast<size_t> (numChannels), 2,
            juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
        micOversampling->initProcessing (static_cast<size_t> (maxBlockSize));
        preOversampling->initProcessing (static_cast<size_t> (maxBlockSize));

        outputGain.reset (sampleRate, 0.02);
        hasSettings = false;
        setSettings (current);
        outputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain ((float) current.outputDb));
    }

    void reset()
    {
        linear.reset();
        micDcBlock.reset();
        preFilter.reset();
        postFilter.reset();
        if (micOversampling) micOversampling->reset();
        if (preOversampling) preOversampling->reset();
    }

    // Kalles fra lydtråden i starten av hver blokk. Koeffisienter regnes
    // bare ut på nytt når noe faktisk er endret.
    void setSettings (const Settings& s)
    {
        if (hasSettings && s == current)
            return;

        current = s;
        hasSettings = true;

        linear.setBands (linearBands (s), sampleRate);

        const auto& target = targetMics()[clampIndex (s.targetMic, targetMics().size())];
        micDcBlock.setBands ({ { EqBand::Type::HighPass, dcBlockHz, 0.0, 0.707 } }, sampleRate);
        micIsTube = target.hasTube;
        micAsym = (float) target.ampAsymmetry;

        const auto& pre = preamps()[clampIndex (s.preamp, preamps().size())];
        preShape = pre.shape;
        preAsym = (float) pre.asymmetry;
        preHeadroomDb = (float) pre.headroomDb;

        auto preBands = pre.preFilter;
        auto postBands = pre.postFilter;
        if (pre.shape != PreampProfile::Shape::Off)
        {
            // Bassen løftes før metning og senkes etter, slik at trafoen
            // metter mer i bassen enn i diskanten.
            preBands.push_back ({ EqBand::Type::LowShelf, 150.0, pre.lfEmphasisDb, 0.6 });
            postBands.insert (postBands.begin(), { EqBand::Type::LowShelf, 150.0, -pre.lfEmphasisDb, 0.6 });
            postBands.push_back ({ EqBand::Type::HighPass, dcBlockHz, 0.0, 0.707 });
        }
        preFilter.setBands (preBands, sampleRate);
        postFilter.setBands (postBands, sampleRate);

        outputGain.setTargetValue (juce::Decibels::decibelsToGain ((float) s.outputDb));
    }

    void process (juce::dsp::AudioBlock<float>& block) noexcept
    {
        linear.process (block);
        processMicAmp (block);
        processPreamp (block);

        for (size_t s = 0; s < block.getNumSamples(); ++s)
        {
            const float g = outputGain.getNextValue();
            for (size_t c = 0; c < block.getNumChannels(); ++c)
                block.getChannelPointer (c)[s] *= g;
        }
    }

    // Kjeden kjører alltid gjennom begge oversamplerne, slik at latensen er
    // den samme uansett innstillinger.
    [[nodiscard]] float getLatencySamples() const
    {
        return (micOversampling != nullptr ? micOversampling->getLatencyInSamples() : 0.0f)
             + (preOversampling != nullptr ? preOversampling->getLatencyInSamples() : 0.0f);
    }

    // Den lineære delen av kjeden som en liste EQ-ledd. Brukes også av testene.
    static std::vector<EqBand> linearBands (const Settings& s)
    {
        std::vector<EqBand> bands;
        const auto& source = sourceMics()[clampIndex (s.sourceMic, sourceMics().size())];
        const auto& target = targetMics()[clampIndex (s.targetMic, targetMics().size())];

        // 1. Fjern kildemikrofonens farge (begrenset invers).
        for (const auto& b : source.response)
            if (b.isInvertible())
                bands.push_back (b.inverted (s.maxInverseBoostDb));

        // 2. Fjern kildens nærhetseffekt, legg på målets for ønsket avstand.
        if (source.gradientFactor > 0.0)
            bands.push_back (proximity::filter (s.sourceDistanceCm, source.gradientFactor, -1.0));
        if (target.gradientFactor > 0.0)
            bands.push_back (proximity::filter (s.targetDistanceCm, target.gradientFactor, +1.0));

        // 3. Legg på målmikrofonens farge.
        for (const auto& b : target.response)
            bands.push_back (b);

        return bands;
    }

    static double linearResponseDb (const Settings& s, double freqHz, double fs)
    {
        double db = 0.0;
        for (const auto& b : linearBands (s))
            db += BiquadCoeffs::make (b, fs).magnitudeDb (freqHz, fs);
        return db + s.outputDb;
    }

private:
    static size_t clampIndex (int i, size_t size)
    {
        return static_cast<size_t> (juce::jlimit (0, (int) size - 1, i));
    }

    void processMicAmp (juce::dsp::AudioBlock<float>& block) noexcept
    {
        auto up = micOversampling->processSamplesUp (block);

        // Drive 0 = helt rent. Rørmikrofoner metter mykere og mer asymmetrisk
        // enn FET-mikrofoner.
        const float drive = (float) current.micDrive;
        const float amount = juce::jlimit (0.0f, 1.0f, drive * 4.0f);
        const float k = 1.0f + (micIsTube ? 7.0f : 4.0f) * drive;
        const float asym = micAsym * (micIsTube ? 1.0f : 0.5f);

        if (amount > 0.0f)
        {
            for (size_t c = 0; c < up.getNumChannels(); ++c)
            {
                auto* d = up.getChannelPointer (c);
                for (size_t s = 0; s < up.getNumSamples(); ++s)
                {
                    const float x = d[s];
                    d[s] = x + amount * (saturation::asymTanh (x, k, asym) - x);
                }
            }
        }

        micOversampling->processSamplesDown (block);

        if (amount > 0.0f && std::abs (asym) > 0.0f)
            micDcBlock.process (block);
    }

    void processPreamp (juce::dsp::AudioBlock<float>& block) noexcept
    {
        preFilter.process (block);

        auto up = preOversampling->processSamplesUp (block);

        if (preShape != PreampProfile::Shape::Off)
        {
            // Inngangsgain driver metningen. Signalet antas å ligge rundt
            // -18 dBFS. Når gain når preampens headroom, er trinnet fullt utstyrt.
            // Vi deler på samme faktor etterpå, så nivået holdes omtrent likt
            // og bare karakteren endres.
            const float g = juce::Decibels::decibelsToGain ((float) current.preampGainDb - preHeadroomDb);
            const float invG = 1.0f / g;

            for (size_t c = 0; c < up.getNumChannels(); ++c)
            {
                auto* d = up.getChannelPointer (c);
                for (size_t s = 0; s < up.getNumSamples(); ++s)
                {
                    const float x = d[s] * g;
                    float y = x;
                    switch (preShape)
                    {
                        case PreampProfile::Shape::ClassA: y = saturation::asymTanh (x, 1.0f, preAsym); break;
                        case PreampProfile::Shape::Tube:   y = saturation::asymTanh (x, 0.8f, preAsym); break;
                        case PreampProfile::Shape::OpAmp:  y = saturation::asymSoftClip (x, 2.5f, preAsym); break;
                        case PreampProfile::Shape::Clean:  y = saturation::asymSoftClip (x, 6.0f, preAsym); break;
                        case PreampProfile::Shape::Off:    break;
                    }
                    d[s] = y * invG;
                }
            }
        }

        preOversampling->processSamplesDown (block);
        postFilter.process (block);
    }

    double sampleRate = 48000.0;
    int channels = 2;
    Settings current;
    bool hasSettings = false;

    FilterChain linear, micDcBlock, preFilter, postFilter;
    std::unique_ptr<juce::dsp::Oversampling<float>> micOversampling, preOversampling;

    bool micIsTube = false;
    float micAsym = 0.0f;
    PreampProfile::Shape preShape = PreampProfile::Shape::Off;
    float preAsym = 0.0f;
    float preHeadroomDb = 18.0f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> outputGain { 1.0f };
};

} // namespace mpe
