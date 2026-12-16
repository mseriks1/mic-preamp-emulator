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

    // Ledd som kan inverteres (peak og shelf) får motsatt forsterkning.
    // Løft begrenses til maxBoostDb, slik at inversen ikke forsterker støy
    // i områder der kildemikrofonen er svak.
    [[nodiscard]] EqBand inverted (double maxBoostDb) const
    {
        EqBand b = *this;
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

    // Koeffisienter etter RBJ Audio EQ Cookbook.
    static BiquadCoeffs make (const EqBand& band, double sampleRate)
    {
        const double f = std::clamp (band.freqHz, 1.0, 0.49 * sampleRate);
        const double w0 = 2.0 * std::numbers::pi * f / sampleRate;
        const double cosw = std::cos (w0);
        const double sinw = std::sin (w0);
        const double q = std::max (band.q, 0.05);
        const double alpha = sinw / (2.0 * q);
        const double A = std::pow (10.0, band.gainDb / 40.0);

        double b0 = 1, b1 = 0, b2 = 0, a0 = 1, a1 = 0, a2 = 0;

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

        switch (band.type)
        {
            case EqBand::Type::Peak:
                b0 = 1 + alpha * A;  b1 = -2 * cosw;  b2 = 1 - alpha * A;
                a0 = 1 + alpha / A;  a1 = -2 * cosw;  a2 = 1 - alpha / A;
                break;

            case EqBand::Type::LowShelf:
            {
                const double s = 2 * std::sqrt (A) * alpha;
                b0 = A * ((A + 1) - (A - 1) * cosw + s);
                b1 = 2 * A * ((A - 1) - (A + 1) * cosw);
                b2 = A * ((A + 1) - (A - 1) * cosw - s);
                a0 = (A + 1) + (A - 1) * cosw + s;
                a1 = -2 * ((A - 1) + (A + 1) * cosw);
                a2 = (A + 1) + (A - 1) * cosw - s;
                break;
            }

            case EqBand::Type::HighShelf:
            {
                const double s = 2 * std::sqrt (A) * alpha;
                b0 = A * ((A + 1) + (A - 1) * cosw + s);
                b1 = -2 * A * ((A - 1) + (A + 1) * cosw);
                b2 = A * ((A + 1) + (A - 1) * cosw - s);
                a0 = (A + 1) - (A - 1) * cosw + s;
                a1 = 2 * ((A - 1) - (A + 1) * cosw);
                a2 = (A + 1) - (A - 1) * cosw - s;
                break;
            }

            case EqBand::Type::HighPass:
                b0 = (1 + cosw) / 2;  b1 = -(1 + cosw);  b2 = (1 + cosw) / 2;
                a0 = 1 + alpha;       a1 = -2 * cosw;    a2 = 1 - alpha;
                break;

            case EqBand::Type::LowPass:
                b0 = (1 - cosw) / 2;  b1 = 1 - cosw;     b2 = (1 - cosw) / 2;
                a0 = 1 + alpha;       a1 = -2 * cosw;    a2 = 1 - alpha;
                break;

            case EqBand::Type::FirstOrderLowShelf:
                break; // håndtert over
        }

        return { b0 / a0, b1 / a0, b2 / a0, a1 / a0, a2 / a0 };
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
