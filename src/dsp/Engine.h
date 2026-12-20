#pragma once

#include "Biquad.h"
#include "Profiles.h"
#include "Proximity.h"
#include "Saturation.h"
#include "Voicing.h"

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
    // Lydtrykket ved målmikrofonen som 0 dBFS svarer til. Styrer hvor hardt mikrofonens
    // forsterker og trafo drives, kalibrert mot profilens maxSplDb (0,5 % THD).
    double sourceSplDb = 110.0;
    bool selfNoise = false;          // legg til målmikrofonens egenstøy
    // Hvor sterkt målmikrofonens og preampens karakter legges på: 0 = bare kildens farge
    // fjernet, 1 = profilen som den er, 2 = dobbelt så tydelig (EQ, harmoniske, dynamikk).
    double character = 1.0;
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
    // Kilde-invers + nærhet + mål. Testen AllCombinationsFitFilterChain sjekker at det holder.
    static constexpr size_t maxBands = 32;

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
        micVoicing.prepare (sampleRate, numChannels);
        preVoicing.prepare (sampleRate, numChannels);
        trafoLowpass.assign (static_cast<size_t> (numChannels), {});
        ribbonState.assign (static_cast<size_t> (numChannels), 0.0f);
        preTrafoLowpass.assign (static_cast<size_t> (numChannels), {});
        preEmph.assign (static_cast<size_t> (numChannels), {});
        deEmph.assign (static_cast<size_t> (numChannels), {});
        micState.assign (static_cast<size_t> (numChannels), {});
        gridLp.assign (static_cast<size_t> (numChannels), {});
        emphasisOwner = nullptr;
        trafoGain = (float) electronics::gainForThd ([] (float x) { return electronics::transformerShape (x); }, 0.01);
        noise.clear();
        for (int c = 0; c < numChannels; ++c)
            noise.emplace_back (0x1234567u + 7919u * (uint32_t) c);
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
        for (auto& f : trafoLowpass) f.reset();
        std::fill (ribbonState.begin(), ribbonState.end(), 0.0f);
        for (auto& f : preTrafoLowpass) f.reset();
        for (auto& ch : preEmph) for (auto& f : ch) f.reset();
        for (auto& ch : deEmph) for (auto& f : ch) f.reset();
        for (auto& st : micState) st = {};
        for (auto& f : gridLp) f.reset();
        micVoicing.reset();
        preVoicing.reset();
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
        micAmp = target.amp;
        micAsym = (float) target.ampAsymmetry;
        micAmpGain = (float) target.ampGain;
        micKnee = electronics::feedbackKnee (target.feedbackDb);
        micScale = juce::Decibels::decibelsToGain ((float) (s.sourceSplDb - target.maxSplDb));
        micTransformer = target.transformer;
        trafoScale = juce::Decibels::decibelsToGain ((float) (s.sourceSplDb - target.transformerSatDb));
        ribbonOn = target.ribbonExcursionDb > 0.0;
        if (ribbonOn)
        {
            // Utsvinget: énpols lavpass ved resonansen (1/f over den), normert til 1 ved 40 Hz.
            const double fc = target.ribbonResonanceHz;
            ribbonCoef = (float) (1.0 - std::exp (-2.0 * juce::MathConstants<double>::pi * fc / (sampleRate * 2.0)));
            ribbonNorm = (float) std::sqrt (1.0 + std::pow (40.0 / fc, 2.0));
            ribbonScale = juce::Decibels::decibelsToGain ((float) (s.sourceSplDb - target.ribbonExcursionDb));
        }
        // Trafoens metning følger fluksen, som er størst i bassen: bare innholdet under
        // ca. 120 Hz går gjennom kurven (regnet på 2x samplerate).
        const auto lp = BiquadCoeffs::make ({ EqBand::Type::LowPass, 120.0, 0.0, 0.707 }, sampleRate * 2.0);
        for (auto& f : trafoLowpass) f.setCoeffs (lp);

        numEmph = std::min<size_t> (target.preEmphasis.size(), maxEmph);
        for (size_t c = 0; c < preEmph.size(); ++c)
            for (size_t i = 0; i < numEmph; ++i)
            {
                if (! hadSameEmphasis (target))
                {
                    preEmph[c][i].reset();
                    deEmph[c][i].reset();
                }
                preEmph[c][i].setCoeffs (BiquadCoeffs::make (target.preEmphasis[i], sampleRate * 2.0));
                deEmph[c][i].setCoeffs (BiquadCoeffs::make (target.preEmphasis[i].inverted (48.0), sampleRate * 2.0));
            }
        emphasisOwner = &target;
        biasShift = (float) target.biasShift;
        gridThreshold = (float) target.gridThreshold;
        gridLoadFrac = (float) (1.0 - std::pow (10.0, -target.gridLoadLfDb / 20.0));
        for (auto& f : gridLp) f.setCoeffs (BiquadCoeffs::make ({ EqBand::Type::LowPass, 150.0, 0.0, 0.707 }, sampleRate * 2.0));
        psuSagDb = (float) target.psuSagDb;
        const double fs2 = sampleRate * 2.0;
        psuCoef = (float) (1.0 - std::exp (-1.0 / (0.001 * target.psuMs * fs2)));
        biasAttack = (float) (1.0 - std::exp (-1.0 / (0.001 * 1.0 * fs2)));
        biasRelease = (float) (1.0 - std::exp (-1.0 / (0.001 * target.biasShiftMs * fs2)));

        const double ch = std::clamp (s.character, 0.0, 2.0);
        {
            auto v = target.voicing;
            v.compressionDb *= ch;
            v.soften = std::min (1.0, v.soften * ch);
            micVoicing.setParams (v);
            // Tube-kurven gir THD omtrent proporsjonal med k, FET/trafo omtrent med k².
            const bool tubeLike = target.amp == electronics::Amp::Tube || target.amp == electronics::Amp::FetSoft;
            const double scale = tubeLike ? ch : std::sqrt (ch);
            voicingK = (float) (target.voicingGain * scale);
        }
        noiseRms = s.selfNoise && target.amp != electronics::Amp::Passive && targetIndexValid (s)
            ? juce::Decibels::decibelsToGain ((float) (target.selfNoiseDbA - s.sourceSplDb), -400.0f)
            : 0.0f;

        const auto& pre = preamps()[clampIndex (s.preamp, preamps().size())];
        preShape = pre.shape;
        preAsym = (float) pre.asymmetry;
        preHeadroomDb = (float) pre.headroomDb;
        {
            auto v = pre.voicing;
            v.compressionDb *= ch;
            v.soften = std::min (1.0, v.soften * ch);
            preVoicing.setParams (pre.shape == PreampProfile::Shape::Off ? VoicingParams {} : v);
        }

        auto preBands = pre.preFilter;
        auto postBands = pre.postFilter;
        preCircuit = pre.hasCircuit;
        if (pre.hasCircuit)
        {
            // Nivå: -18 dBFS gir 0 dBu ut ved gain 10 dB.
            const double outAtFullScale = 18.0 + s.preampGainDb - 10.0;
            preCircuitScale = (float) std::pow (10.0, (outAtFullScale - pre.maxOutputDbu) / 20.0);
            preCircuitKnee = (float) pre.circuitKnee;
            preCircuitH2 = (float) pre.circuitH2;
            preOutTrafo = pre.outputTransformerSatDbu > 0.0;
            preOutTrafoScale = (float) std::pow (10.0, (outAtFullScale - pre.outputTransformerSatDbu) / 20.0);
            const auto preLp = BiquadCoeffs::make ({ EqBand::Type::LowPass, 120.0, 0.0, 0.707 }, sampleRate * 4.0);
            for (auto& f : preTrafoLowpass) f.setCoeffs (preLp);

            // Mikrofonen belastes av preampens inngangsimpedans.
            for (const auto& b : loadingBands (target, pre))
                preBands.push_back (b);
            postBands.push_back ({ EqBand::Type::HighPass, dcBlockHz, 0.0, 0.707 });
        }
        else if (pre.shape != PreampProfile::Shape::Off)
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
        addSelfNoise (block);
        processMicAmp (block);
        micVoicing.process (block);
        processPreamp (block);
        preVoicing.process (block);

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
        //    Er den ene siden «None», brukes den andre sidens polarmønster for begge avstandene,
        //    slik at opptakets egen nærhetseffekt beholdes og bare avstandsforskjellen endres.
        //    (Tidligere ble målets nærhetseffekt lagt oppå et opptak som allerede hadde sin.)
        const double sourceGf = source.neutral ? target.gradientFactor : source.gradientFactor;
        const double targetGf = target.neutral ? source.gradientFactor : target.gradientFactor;
        if (sourceGf > 0.0)
            bands.push_back (proximity::filter (s.sourceDistanceCm, sourceGf, -1.0));
        if (targetGf > 0.0)
            bands.push_back (proximity::filter (s.targetDistanceCm, targetGf, +1.0));

        // 3. Legg på målmikrofonens farge, skalert med «Character».
        const double ch = std::clamp (s.character, 0.0, 2.0);
        for (auto b : target.response)
        {
            b.gainDb *= ch;
            bands.push_back (b);
        }

        return bands;
    }

    // Mikrofonens utgangsimpedans mot preampens inngangsimpedans, som EQ-ledd normert ved 1 kHz.
    // Aktive mikrofoner har lav, flat impedans (nesten ingen virkning). Passive har en topp ved
    // resonansen (bånd: båndresonansen, dynamiske: membranresonansen) og stiger i diskanten
    // (trafoens lekkasjeinduktans, svingspolens induktans). Formen er anslag; nivåene følger
    // impedansene.
    static std::vector<EqBand> loadingBands (const MicProfile& mic, const PreampProfile& pre)
    {
        if (pre.inputImpedanceOhm <= 0.0 || mic.neutral)
            return {};
        const bool passive = mic.amp == electronics::Amp::Passive;
        const bool ribbon = mic.ribbonExcursionDb > 0.0;
        const double r0 = mic.outputImpedanceOhm > 0.0 ? mic.outputImpedanceOhm : (passive ? 250.0 : 100.0);
        const double resHz = ribbon ? mic.ribbonResonanceHz * 1.5 : 150.0;
        const double resFactor = passive ? (ribbon ? 4.0 : 2.0) : 1.0;
        const double hfFactor = passive ? (ribbon ? 2.0 : 4.0) : 1.0; // impedans ved 20 kHz / ved 1 kHz
        const double zin = pre.inputImpedanceOhm;
        auto lossDb = [zin] (double z) { return 20.0 * std::log10 (zin / (zin + z)); };
        const double ref = lossDb (r0);
        std::vector<EqBand> out;
        if (resFactor > 1.0)
            out.push_back ({ EqBand::Type::Peak, resHz, lossDb (r0 * resFactor) - ref, 1.0 });
        if (hfFactor > 1.0)
            out.push_back ({ EqBand::Type::HighShelf, 12000.0, lossDb (r0 * hfFactor) - ref, 0.7 });
        return out;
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

    bool hadSameEmphasis (const MicProfile& target) const { return emphasisOwner == &target; }

    static bool targetIndexValid (const Settings& s)
    {
        return s.targetMic > 0 && s.targetMic < (int) targetMics().size();
    }

    void addSelfNoise (juce::dsp::AudioBlock<float>& block) noexcept
    {
        if (noiseRms <= 0.0f)
            return;
        const auto chans = std::min (block.getNumChannels(), noise.size());
        for (size_t c = 0; c < chans; ++c)
        {
            auto* d = block.getChannelPointer (c);
            for (size_t s = 0; s < block.getNumSamples(); ++s)
                d[s] += noiseRms * noise[c].next();
        }
    }

    void processMicAmp (juce::dsp::AudioBlock<float>& block) noexcept
    {
        auto up = micOversampling->processSamplesUp (block);

        const bool useAmp = micAmp != electronics::Amp::Passive;
        const bool useVoicing = voicingK > 1.0e-6f;
        if (useAmp || micTransformer || useVoicing || ribbonOn)
        {
            // Signalet skaleres slik at 1.0 tilsvarer mikrofonens maxSplDb. Der gir
            // forsterkeren 0,5 % THD, som i produsentens data.
            const float k = micAmpGain;
            const float scale = micScale, invScale = 1.0f / scale;
            const float tScale = trafoScale, invTScale = 1.0f / trafoScale;
            const float kt = trafoGain, invKt = 1.0f / trafoGain;
            const bool dynamicModel = useAmp && (biasShift > 0.0f || psuSagDb > 0.0f || gridLoadFrac > 0.0f);

            const auto chans = std::min (up.getNumChannels(), trafoLowpass.size());
            for (size_t c = 0; c < chans; ++c)
            {
                auto* d = up.getChannelPointer (c);
                auto& lp = trafoLowpass[c];
                auto& pre = preEmph[c];
                auto& de = deEmph[c];
                auto& st = micState[c];
                for (size_t s = 0; s < up.getNumSamples(); ++s)
                {
                    float x = d[s];

                    // 1. Kapselens diskant treffer røret før forsterkerens de-emphasis.
                    for (size_t i = 0; i < numEmph; ++i)
                        x = pre[i].process (x);

                    // Gitterstrøm belaster kapselen: bassen synker litt mens den varer.
                    if (gridLoadFrac > 0.0f)
                    {
                        const float lf = (float) gridLp[c].process (x);
                        x -= gridLoadFrac * std::min (st.bias, 1.0f) * lf;
                    }

                    // 2. Rør/FET-trinnet, med strømforsyning og arbeidspunkt som følger signalet.
                    if (useAmp)
                    {
                        const float u = x * scale;
                        float kEff = k, gGain = 1.0f, asym = micAsym;
                        if (dynamicModel)
                        {
                            const float a = std::abs (u);
                            st.psu += psuCoef * (a - st.psu);
                            const float grid = std::max (0.0f, u - gridThreshold) / (1.0f - gridThreshold) * 0.5f;
                            st.bias += (grid > st.bias ? biasAttack : biasRelease) * (grid - st.bias);
                            const float sagDb = psuSagDb * std::min (st.psu, 2.0f);
                            gGain = std::exp (-0.11512925f * sagDb); // dB -> lineær
                            kEff = k / gGain;
                            asym = micAsym + biasShift * std::min (st.bias, 1.0f);
                        }
                        x = electronics::ampShape (micAmp, kEff * u, asym, micKnee) / kEff * gGain * invScale;
                    }
                    if (useVoicing)
                    {
                        // Harmoniske ved normalt nivå: -18 dBFS gir profilens harmonicsDb.
                        constexpr float nominal = 0.125f;
                        x = electronics::voicingShape (micAmp, voicingK * x / nominal, micAsym) / voicingK * nominal;
                    }

                    // 3. De-emphasis (motkoblingen) tar diskanten ned igjen.
                    for (size_t i = 0; i < numEmph; ++i)
                        x = de[i].process (x);

                    // 4. Utgangstrafoen.
                    if (micTransformer)
                    {
                        // Bassen deles ut, går gjennom kjernekurven og legges tilbake.
                        // Lineært er summen identisk med inngangen.
                        const float low = (float) lp.process (x) * tScale;
                        x += (electronics::transformerShape (kt * low) * invKt - low) * invTScale;
                    }
                    // 5. Båndets utsving (båndmikrofoner): mest i bassen, som 1/f.
                    if (ribbonOn)
                    {
                        auto& rs = ribbonState[c];
                        rs += ribbonCoef * (x - rs);
                        const float disp = rs * ribbonNorm * ribbonScale;
                        x += (electronics::transformerShape (kt * disp) * invKt - disp) / ribbonScale;
                    }
                    d[s] = x;
                }
            }
        }

        micOversampling->processSamplesDown (block);

        if ((useAmp || useVoicing) && std::abs (micAsym) > 0.0f)
            micDcBlock.process (block);
    }

    void processPreamp (juce::dsp::AudioBlock<float>& block) noexcept
    {
        preFilter.process (block);

        auto up = preOversampling->processSamplesUp (block);

        if (preCircuit)
        {
            const float s0 = preCircuitScale, inv0 = 1.0f / preCircuitScale;
            const float n = preCircuitKnee, h2 = preCircuitH2;
            const float ts = preOutTrafoScale, invTs = 1.0f / preOutTrafoScale;
            const float kt = trafoGain, invKt = 1.0f / trafoGain;
            const auto chans = std::min (up.getNumChannels(), preTrafoLowpass.size());
            for (size_t c = 0; c < chans; ++c)
            {
                auto* d = up.getChannelPointer (c);
                auto& lp = preTrafoLowpass[c];
                for (size_t s = 0; s < up.getNumSamples(); ++s)
                {
                    // Forsterkertrinnet: 1.0 svarer til maks utgangsnivå.
                    const float u = d[s] * s0;
                    float x = (electronics::feedbackShape (u, n, 0.0f) + h2 * u * u / (1.0f + u * u)) * inv0;
                    // Utgangstrafoen metter i bassen ved høyt utgangsnivå.
                    if (preOutTrafo)
                    {
                        const float low = (float) lp.process (x) * ts;
                        x += (electronics::transformerShape (kt * low) * invKt - low) * invTs;
                    }
                    d[s] = x;
                }
            }
        }
        else if (preShape != PreampProfile::Shape::Off)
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

    electronics::Amp micAmp = electronics::Amp::Passive;
    float micKnee = 0.0f;
    float micAsym = 0.0f, micAmpGain = 1.0f, micScale = 1.0f, trafoScale = 1.0f, noiseRms = 0.0f;
    bool micTransformer = false;
    float trafoGain = 1.0f, voicingK = 0.0f;
    bool ribbonOn = false;
    float ribbonCoef = 0.0f, ribbonNorm = 1.0f, ribbonScale = 1.0f;
    std::vector<float> ribbonState;
    static constexpr size_t maxEmph = 4;
    std::vector<std::array<Biquad, maxEmph>> preEmph, deEmph;
    size_t numEmph = 0;
    const MicProfile* emphasisOwner = nullptr;
    struct MicState { float psu = 0.0f, bias = 0.0f; };
    std::vector<MicState> micState;
    std::vector<Biquad> gridLp;
    float gridThreshold = 0.5f, gridLoadFrac = 0.0f;
    float biasShift = 0.0f, psuSagDb = 0.0f, psuCoef = 0.0f, biasAttack = 0.0f, biasRelease = 0.0f;
    Voicing micVoicing, preVoicing;
    std::vector<Biquad> trafoLowpass;
    std::vector<electronics::Noise> noise;
    PreampProfile::Shape preShape = PreampProfile::Shape::Off;
    bool preCircuit = false, preOutTrafo = false;
    float preCircuitScale = 1.0f, preCircuitKnee = 4.0f, preCircuitH2 = 0.0f, preOutTrafoScale = 1.0f;
    std::vector<Biquad> preTrafoLowpass;
    float preAsym = 0.0f;
    float preHeadroomDb = 18.0f;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> outputGain { 1.0f };
};

} // namespace mpe
