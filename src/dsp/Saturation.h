#pragma once

#include <cmath>

namespace mpe::saturation
{

// Asymmetrisk tanh: gir både 2. og 3. harmonisk, typisk for rør og
// klasse A-trinn. Normalisert slik at småsignalforsterkningen er 1 og
// utgangen er 0 når inngangen er 0.
inline float asymTanh (float x, float k, float asym) noexcept
{
    const float t0 = std::tanh (k * asym);
    const float slope = k * (1.0f - t0 * t0);
    return (std::tanh (k * (x + asym)) - t0) / slope;
}

// Hardere, mest symmetrisk kne: dominerende 3. harmonisk, typisk for
// op-amp-trinn som går mot klipping.
inline float softClip (float x, float n) noexcept
{
    return x / std::pow (1.0f + std::pow (std::abs (x), n), 1.0f / n);
}

inline float asymSoftClip (float x, float n, float asym) noexcept
{
    // Derivert av softClip i 'asym' er tilnærmet 1 for små asym-verdier.
    return softClip (x + asym, n) - softClip (asym, n);
}

} // namespace mpe::saturation
