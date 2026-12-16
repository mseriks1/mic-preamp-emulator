#pragma once

#include "Biquad.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace mpe::proximity
{

// Nærhetseffekt for en førsteordens gradientmikrofon.
//
// For en mikrofon med gradientandel g (0 = kule, 0.5 = nyre, 1 = åtte) er
// forholdet mellom respons på avstand r og i fjernfelt ved frekvens f:
//
//     |H| = sqrt(1 + (fc / f)^2),   fc = g * c / (2 pi r)
//
// Det er nøyaktig responsen til et førsteordens filter med nullpunkt i fc.
// Vi legger til en pol maxBoostDb under, slik at løftet flater ut i bunnen,
// slik ekte mikrofoner gjør på grunn av membranresonans og innebygd basskutt.

constexpr double speedOfSound = 343.0;  // m/s
constexpr double maxBoostDb = 18.0;

inline double cornerHz (double distanceCm, double gradientFactor)
{
    const double r = std::max (distanceCm, 1.0) / 100.0;
    return gradientFactor * speedOfSound / (2.0 * std::numbers::pi * r);
}

// Filteret som legger til (sign = +1) eller fjerner (sign = -1) nærhetseffekt.
inline EqBand filter (double distanceCm, double gradientFactor, double sign)
{
    return { EqBand::Type::FirstOrderLowShelf,
             cornerHz (distanceCm, gradientFactor),
             sign * maxBoostDb,
             0.707 };
}

// Løft i dB ved en gitt frekvens (analog respons, til testing og visning).
inline double boostDb (double distanceCm, double gradientFactor, double freqHz = 100.0)
{
    if (gradientFactor <= 0.0)
        return 0.0;
    const double fz = cornerHz (distanceCm, gradientFactor);
    const double fp = fz / std::pow (10.0, maxBoostDb / 20.0);
    return 10.0 * std::log10 ((freqHz * freqHz + fz * fz) / (freqHz * freqHz + fp * fp));
}

} // namespace mpe::proximity
