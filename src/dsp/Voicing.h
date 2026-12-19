#pragma once

#include "Biquad.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include <juce_dsp/juce_dsp.h>

namespace mpe
{

// Dynamisk karakter ved normalt nivå: det man hører på klassiske rør- og trafo-
// mikrofoner og preamper selv når de ikke er overstyrt.
//
//   compressionDb  myk, programavhengig kompresjon («glue»): hvor mange dB toppene
//                  ved -6 dBFS dempes. Rør og trafo komprimerer mykt.
//   soften         0..1, demper diskanten bare i raske transienter (konsonanter,
//                  anslag). Rør, trafo og bånd runder av transientene; transformatorløse
//                  FET-mikrofoner gjør det nesten ikke.
//
// Alle tall i profilene er anslag («voicing»), ikke målinger. Se README.
struct VoicingParams
{
    double compressionDb = 0.0;
    double soften = 0.0;

    bool active() const { return compressionDb > 0.01 || soften > 0.001; }
};

class Voicing
{
public:
    void prepare (double sampleRate, int numChannels)
    {
        fs = sampleRate;
        hfSplit.assign ((size_t) numChannels, {});
        const auto lp = BiquadCoeffs::make ({ EqBand::Type::LowPass, 3500.0, 0.0, 0.707 }, fs);
        for (auto& f : hfSplit) f.setCoeffs (lp);

        auto coeff = [this] (double ms) { return (float) std::exp (-1.0 / (0.001 * ms * fs)); };
        compAttack = coeff (8.0);
        compRelease = coeff (150.0);
        fastAttack = coeff (0.3);
        fastRelease = coeff (25.0);
        slowCoeff = coeff (40.0);
        avgCoeff = coeff (300.0);
        reset();
    }

    void reset()
    {
        for (auto& f : hfSplit) f.reset();
        compEnv = 0.0f;
        hfFast = hfSlow = 0.0f;
        hfAvg = 1.0f;
    }

    void setParams (const VoicingParams& p) { params = p; }

    void process (juce::dsp::AudioBlock<float>& block) noexcept
    {
        if (! params.active())
            return;

        const auto chans = std::min (block.getNumChannels(), hfSplit.size());
        const auto n = block.getNumSamples();
        const float compDb = (float) params.compressionDb;
        const float soften = (float) params.soften;

        for (size_t s = 0; s < n; ++s)
        {
            // Lenket detektor over kanalene.
            float peak = 0.0f, hfPeak = 0.0f;
            float lows[8] {}, highs[8] {};
            for (size_t c = 0; c < chans && c < 8; ++c)
            {
                const float x = block.getChannelPointer (c)[s];
                const float low = (float) hfSplit[c].process (x);
                lows[c] = low;
                highs[c] = x - low;
                peak = std::max (peak, std::abs (x));
                hfPeak = std::max (hfPeak, std::abs (highs[c]));
            }

            // Kompresjon: myk kurve fra -30 dBFS, compDb demping ved -6 dBFS, stigende videre.
            const float a = peak > compEnv ? compAttack : compRelease;
            compEnv = a * compEnv + (1.0f - a) * peak;
            const float levelDb = 20.0f * std::log10 (compEnv + 1.0e-9f);
            const float over = std::clamp ((levelDb + 30.0f) / 24.0f, 0.0f, 1.6f);
            const float gain = std::pow (10.0f, -compDb * over * over / 20.0f);

            // Transientmykning: hvor mye den raske diskant-konvolutten ligger over den trege.
            const float fa = hfPeak > hfFast ? fastAttack : fastRelease;
            hfFast = fa * hfFast + (1.0f - fa) * hfPeak;
            hfSlow = slowCoeff * hfSlow + (1.0f - slowCoeff) * hfPeak;
            const float jumpDb = 20.0f * std::log10 ((hfFast + 1.0e-7f) / (hfSlow + 1.0e-7f));
            const float rawHf = std::pow (10.0f, -soften * std::clamp (jumpDb, 0.0f, 12.0f) * 0.5f / 20.0f);
            // Normaliser mot gjennomsnittet siste ca. 300 ms, slik at bare transientene
            // formes og den langsiktige tonebalansen (som EQ-profilen allerede beskriver) står.
            hfAvg = avgCoeff * hfAvg + (1.0f - avgCoeff) * rawHf;
            const float hfGain = std::min (1.0f, rawHf / std::max (hfAvg, 0.25f));

            for (size_t c = 0; c < chans && c < 8; ++c)
                block.getChannelPointer (c)[s] = gain * (lows[c] + hfGain * highs[c]);
        }
    }

private:
    double fs = 48000.0;
    VoicingParams params;
    std::vector<Biquad> hfSplit;
    float compAttack = 0.0f, compRelease = 0.0f, fastAttack = 0.0f, fastRelease = 0.0f, slowCoeff = 0.0f, avgCoeff = 0.0f;
    float hfAvg = 1.0f;
    float compEnv = 0.0f, hfFast = 0.0f, hfSlow = 0.0f;
};

} // namespace mpe
