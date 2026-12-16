"""RBJ biquads, identical to src/dsp/Biquad.h so fitted bands sound the same in the plugin."""

from __future__ import annotations

import numpy as np

BAND_TYPES = ("peak", "lowshelf", "highshelf", "highpass", "lowpass")


def coeffs(band_type: str, freq: float, gain_db: float, q: float, fs: float):
    """Return normalised (b0, b1, b2, a1, a2)."""
    f = float(np.clip(freq, 1.0, 0.49 * fs))
    w0 = 2.0 * np.pi * f / fs
    cosw, sinw = np.cos(w0), np.sin(w0)
    q = max(q, 0.05)
    alpha = sinw / (2.0 * q)
    A = 10.0 ** (gain_db / 40.0)

    if band_type == "peak":
        b = (1 + alpha * A, -2 * cosw, 1 - alpha * A)
        a = (1 + alpha / A, -2 * cosw, 1 - alpha / A)
    elif band_type == "lowshelf":
        s = 2 * np.sqrt(A) * alpha
        b = (A * ((A + 1) - (A - 1) * cosw + s), 2 * A * ((A - 1) - (A + 1) * cosw), A * ((A + 1) - (A - 1) * cosw - s))
        a = ((A + 1) + (A - 1) * cosw + s, -2 * ((A - 1) + (A + 1) * cosw), (A + 1) + (A - 1) * cosw - s)
    elif band_type == "highshelf":
        s = 2 * np.sqrt(A) * alpha
        b = (A * ((A + 1) + (A - 1) * cosw + s), -2 * A * ((A - 1) + (A + 1) * cosw), A * ((A + 1) + (A - 1) * cosw - s))
        a = ((A + 1) - (A - 1) * cosw + s, 2 * ((A - 1) - (A + 1) * cosw), (A + 1) - (A - 1) * cosw - s)
    elif band_type == "highpass":
        b = ((1 + cosw) / 2, -(1 + cosw), (1 + cosw) / 2)
        a = (1 + alpha, -2 * cosw, 1 - alpha)
    elif band_type == "lowpass":
        b = ((1 - cosw) / 2, 1 - cosw, (1 - cosw) / 2)
        a = (1 + alpha, -2 * cosw, 1 - alpha)
    else:
        raise ValueError(f"unknown band type: {band_type}")

    a0 = a[0]
    return (b[0] / a0, b[1] / a0, b[2] / a0, a[1] / a0, a[2] / a0)


def magnitude_db(band: dict, freqs: np.ndarray, fs: float) -> np.ndarray:
    b0, b1, b2, a1, a2 = coeffs(band["type"], band["freq"], band.get("gain", 0.0), band.get("q", 0.707), fs)
    z1 = np.exp(-1j * 2 * np.pi * np.asarray(freqs) / fs)
    z2 = z1 * z1
    h = (b0 + b1 * z1 + b2 * z2) / (1 + a1 * z1 + a2 * z2)
    return 20 * np.log10(np.maximum(np.abs(h), 1e-12))


def cascade_db(bands: list[dict], freqs: np.ndarray, fs: float) -> np.ndarray:
    total = np.zeros_like(np.asarray(freqs, dtype=float))
    for band in bands:
        total += magnitude_db(band, freqs, fs)
    return total


def apply(bands: list[dict], x: np.ndarray, fs: float) -> np.ndarray:
    """Filter a signal through the cascade (used for tests and auditioning)."""
    from scipy.signal import lfilter

    y = np.asarray(x, dtype=float)
    for band in bands:
        b0, b1, b2, a1, a2 = coeffs(band["type"], band["freq"], band.get("gain", 0.0), band.get("q", 0.707), fs)
        y = lfilter([b0, b1, b2], [1.0, a1, a2], y)
    return y
