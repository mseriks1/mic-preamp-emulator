#pragma once

#include "Saturation.h"

#include <cmath>
#include <cstdint>

namespace mpe::electronics
{

// Mikrofonens elektronikk utover kapsel-EQ: forsterkertrinn, utgangstrafo og egenstøy.
// Nivåene er kalibrert mot produsentenes data: "maxSplDb" er lydtrykket der
// mikrofonen gir 0,5 % THD, "selfNoiseDbA" er ekvivalent støynivå (dB-A).

// FetSoft: FET-elektronikk med bevisst rørlik lydkrets (Neumann TLM 67 og TLM 49):
// myk, asymmetrisk metning der THD stiger omtrent proporsjonalt med nivået, som et rør.
enum class Amp { Passive, Fet, Tube, FetSoft };

// Negativ tilbakekobling rundt trinnet: kurven holdes nesten rett til trinnet går tomt,
// og knekker så brått (kne-skarphet n). Tilbakekoblingen tar også ned asymmetrien, så det
// som er igjen av 2. harmonisk kommer først nær taket. Småsignalforsterkning 1.
inline float feedbackShape (float x, float n, float asym) noexcept
{
    const float ceiling = x >= 0.0f ? 1.0f + asym : 1.0f - asym;
    const float r = std::abs (x) / ceiling;
    return x / std::pow (1.0f + std::pow (r, n), 1.0f / n);
}

// Kne-skarphet for en gitt tilbakekobling (dB): 0 dB gir 0 (ingen tilbakekobling).
inline float feedbackKnee (double feedbackDb) noexcept
{
    return feedbackDb > 0.0 ? (float) (2.0 + feedbackDb / 4.0) : 0.0f;
}

// Forsterkertrinnets kurve. Rør: myk, asymmetrisk (mest 2. harmonisk).
// FET: hardere kne, mindre asymmetri. Begge har småsignalforsterkning 1.
// Med tilbakekobling (knee > 0) brukes feedbackShape i stedet.
inline float ampShape (Amp amp, float x, float asym, float knee = 0.0f) noexcept
{
    if (knee > 0.0f && amp != Amp::Passive)
        return feedbackShape (x, knee, asym * 0.3f);
    switch (amp)
    {
        case Amp::Tube:
        case Amp::FetSoft: return saturation::asymTanh (x, 1.0f, asym);
        case Amp::Fet:     return saturation::asymSoftClip (x, 2.5f, asym * 0.5f);
        case Amp::Passive: break;
    }
    return x;
}

// Harmoniske ved normalt nivå («voicing»). Passive mikrofoner (bånd, dynamisk) får
// sin farge fra trafoen, som gir mest 3. harmonisk.
inline float voicingShape (Amp amp, float x, float asym) noexcept
{
    if (amp == Amp::Passive)
        return std::tanh (x);
    return ampShape (amp, x, asym);
}

// Trafokjernen metter symmetrisk (mest 3. harmonisk), og mest i bassen.
inline float transformerShape (float x) noexcept
{
    return std::tanh (x);
}

// THD for en sinus med amplitude 1 gjennom f(k*x)/k.
template <typename Fn>
double thd (Fn&& fn, double k)
{
    constexpr int n = 256;
    constexpr double twoPi = 6.283185307179586;
    double re[10] = {}, im[10] = {};
    for (int i = 0; i < n; ++i)
    {
        const double ph = twoPi * i / n;
        const double y = fn ((float) (k * std::sin (ph))) / k;
        for (int h = 1; h < 10; ++h)
        {
            re[h] += y * std::cos (h * ph);
            im[h] += y * std::sin (h * ph);
        }
    }
    const double h1 = std::hypot (re[1], im[1]);
    double sum = 0.0;
    for (int h = 2; h < 10; ++h)
        sum += re[h] * re[h] + im[h] * im[h];
    return h1 > 0.0 ? std::sqrt (sum) / h1 : 0.0;
}

// Finn k slik at en sinus med amplitude 1 gir 'target' THD (f.eks. 0.005).
template <typename Fn>
double gainForThd (Fn&& fn, double target)
{
    double lo = 1.0e-4, hi = 20.0;
    for (int i = 0; i < 60; ++i)
    {
        const double mid = std::sqrt (lo * hi);
        (thd (fn, mid) < target ? lo : hi) = mid;
    }
    return std::sqrt (lo * hi);
}

// Rask, deterministisk støygenerator (tilnærmet gaussisk, RMS 1).
class Noise
{
public:
    explicit Noise (uint32_t seed = 0x9e3779b9u) : state (seed == 0 ? 1u : seed) {}

    float next() noexcept
    {
        // Sum av fire uniforme verdier, skalert til RMS 1.
        float s = 0.0f;
        for (int i = 0; i < 4; ++i)
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            s += (float) state * (1.0f / 4294967296.0f) - 0.5f;
        }
        return s * 1.7320508f; // sqrt(12/4)
    }

private:
    uint32_t state;
};

} // namespace mpe::electronics
