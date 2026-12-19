#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <numbers>

namespace mpe
{

// Ett EQ-ledd i en mikrofon- eller preamp-profil.
struct EqBand
{
    // FirstOrderLowShelf: nærhetseffekt. freqHz = hjørnefrekvens, gainDb = maks løft
    // (positiv) eller maks kutt (negativ) i bunnen.
    enum class Type { Peak, LowShelf, HighShelf, HighPass, LowPass, FirstOrderLowShelf };

    Type type = Type::Peak;
    double freqHz = 1000.0;
    double gainDb = 0.0;
    double q = 0.707;
    // Sann: leddet er den eksakte inversen (1/H) av leddet beskrevet over.
    bool reciprocal = false;

    // Ledd som kan inverteres (peak og shelf). Er løftet innenfor maxBoostDb, blir inversen
    // eksakt (1/H). Ellers får leddet motsatt forsterkning begrenset til maxBoostDb, slik at
    // inversen ikke forsterker støy i områder der kildemikrofonen er svak.
    [[nodiscard]] EqBand inverted (double maxBoostDb) const
    {
        EqBand b = *this;
        if (-gainDb <= maxBoostDb)
            b.reciprocal = ! reciprocal;
        else
            b.gainDb = std::min (-gainDb, maxBoostDb);
        return b;
    }

    [[nodiscard]] bool isInvertible() const
    {
        return type == Type::Peak || type == Type::LowShelf || type == Type::HighShelf
            || type == Type::FirstOrderLowShelf;
    }
};

struct BiquadCoeffs
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;

    // Koeffisienter: RBJ Audio EQ Cookbook-prototyper, amplitudetilpasset (se matched()).
    static BiquadCoeffs make (const EqBand& band, double sampleRate)
    {
        if (band.reciprocal)
        {
            EqBand forward = band;
            forward.reciprocal = false;
            const auto c = make (forward, sampleRate);
            // 1/H: teller og nevner bytter plass (telleren er minimumfase, så dette er stabilt).
            return { 1.0 / c.b0, c.a1 / c.b0, c.a2 / c.b0, c.b1 / c.b0, c.b2 / c.b0 };
        }

        const double f = std::clamp (band.freqHz, 1.0, 0.49 * sampleRate);
        const double q = std::max (band.q, 0.05);

        if (band.type == EqBand::Type::FirstOrderLowShelf)
        {
            // H(s) = (s + wz) / (s + wp). For løft ligger nullpunktet på
            // hjørnefrekvensen og polen G ganger lavere; for kutt omvendt.
            // Bilineær transform uten prewarp (lave frekvenser).
            const double wc = 2.0 * std::numbers::pi * f;
            const double g = std::pow (10.0, std::abs (band.gainDb) / 20.0);
            const double wz = band.gainDb >= 0 ? wc : wc / g;
            const double wp = band.gainDb >= 0 ? wc / g : wc;
            const double k = 2.0 * sampleRate;
            return { (k + wz) / (k + wp), (wz - k) / (k + wp), 0.0, (wp - k) / (k + wp), 0.0 };
        }

        return matched (band.type, f, band.gainDb, q, sampleRate);
    }

    // Respons for den analoge prototypen (RBJ cookbook) ved frekvens f.
    static std::complex<double> analog (EqBand::Type type, double f0, double gainDb, double q, double f)
    {
        const std::complex<double> s (0.0, f / f0);
        const double A = std::pow (10.0, gainDb / 40.0);
        const double sa = std::sqrt (A);
        switch (type)
        {
            case EqBand::Type::Peak:      return (s * s + s * (A / q) + 1.0) / (s * s + s / (A * q) + 1.0);
            case EqBand::Type::LowShelf:  return A * (s * s + s * (sa / q) + A) / (A * s * s + s * (sa / q) + 1.0);
            case EqBand::Type::HighShelf: return A * (A * s * s + s * (sa / q) + 1.0) / (s * s + s * (sa / q) + A);
            case EqBand::Type::HighPass:  return s * s / (s * s + s / q + 1.0);
            case EqBand::Type::LowPass:   return 1.0 / (s * s + s / q + 1.0);
            case EqBand::Type::FirstOrderLowShelf: break;
        }
        return 1.0;
    }

    // Biquad som følger den analoge kurven: polene avbildes eksakt (z = e^{sT}), og telleren
    // løses slik at amplituden er lik den analoge ved DC, Nyquist og båndets frekvens
    // (M. Vicanek, «Matched Second Order Digital Filters», 2016). Da blir diskanten nesten lik
    // ved 44,1, 48 og 96 kHz, i motsetning til bilineær RBJ. Identisk med tools/measure/rbj.py.
    static BiquadCoeffs matched (EqBand::Type type, double f0, double gainDb, double q, double fs)
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        double fp = f0, qp = q;
        if (type == EqBand::Type::Peak)      qp = A * q;
        if (type == EqBand::Type::LowShelf)  fp = f0 / std::sqrt (A);
        if (type == EqBand::Type::HighShelf) fp = f0 * std::sqrt (A);

        const double w = 2.0 * std::numbers::pi * fp / fs;
        const double zeta = 1.0 / (2.0 * qp);
        double a1;
        if (zeta < 1.0)
            a1 = -2.0 * std::exp (-zeta * w) * std::cos (w * std::sqrt (1.0 - zeta * zeta));
        else
        {
            const double r = std::sqrt (zeta * zeta - 1.0);
            a1 = -(std::exp (w * (-zeta + r)) + std::exp (w * (-zeta - r)));
        }
        const double a2 = std::exp (-2.0 * zeta * w);

        auto mag2 = [&] (double f) { return std::norm (analog (type, f0, gainDb, q, f)); };

        const double A0 = (1 + a1 + a2) * (1 + a1 + a2);
        const double A1 = (1 - a1 + a2) * (1 - a1 + a2);
        const double A2 = -4.0 * a2;
        const double fm = std::min (f0, 0.4 * fs);
        const double p1 = std::pow (std::sin (std::numbers::pi * fm / fs), 2.0);
        const double p0 = 1.0 - p1;
        const double p2 = 4.0 * p0 * p1;
        const double B0 = mag2 (1.0e-9 * f0) * A0;
        const double B1 = mag2 (fs / 2.0) * A1;
        const double B2 = (mag2 (fm) * (A0 * p0 + A1 * p1 + A2 * p2) - B0 * p0 - B1 * p1) / p2;
        const double s0 = std::sqrt (B0), s1 = std::sqrt (B1);
        const double W = 0.5 * (s0 + s1);
        const double b0 = 0.5 * (W + std::sqrt (std::max (W * W + B2, 0.0)));
        const double b1 = 0.5 * (s0 - s1);
        const double b2 = -B2 / (4.0 * b0);
        return { b0, b1, b2, a1, a2 };
    }

    [[nodiscard]] double magnitudeDb (double freqHz, double sampleRate) const
    {
        const double w = 2.0 * std::numbers::pi * freqHz / sampleRate;
        const std::complex<double> z1 = std::polar (1.0, -w);
        const std::complex<double> z2 = z1 * z1;
        const auto h = (b0 + b1 * z1 + b2 * z2) / (1.0 + a1 * z1 + a2 * z2);
        return 20.0 * std::log10 (std::max (std::abs (h), 1e-12));
    }
};

// Biquad i transponert direkte form II, i double for lav støy ved lave frekvenser.
class Biquad
{
public:
    void setCoeffs (const BiquadCoeffs& c) noexcept { coeffs = c; }
    void reset() noexcept { s1 = s2 = 0.0; }
    [[nodiscard]] const BiquadCoeffs& getCoeffs() const noexcept { return coeffs; }

    inline float process (float in) noexcept
    {
        const double x = in;
        const double y = coeffs.b0 * x + s1;
        s1 = coeffs.b1 * x - coeffs.a1 * y + s2;
        s2 = coeffs.b2 * x - coeffs.a2 * y;
        return static_cast<float> (y);
    }

private:
    BiquadCoeffs coeffs;
    double s1 = 0.0, s2 = 0.0;
};

} // namespace mpe
