"""Biquads (RBJ cookbook prototypes, magnitude-matched design), identical to src/dsp/Biquad.h
so fitted bands sound the same in the plugin at any sample rate."""

from __future__ import annotations

import numpy as np

BAND_TYPES = ("peak", "lowshelf", "highshelf", "highpass", "lowpass")


def analog_response(band_type: str, freq: float, gain_db: float, q: float, f) -> np.ndarray:
    """Complex response of the analog prototype (RBJ cookbook definitions) at frequencies f."""
    s = 1j * np.asarray(f, dtype=float) / freq
    A = 10.0 ** (gain_db / 40.0)
    q = max(q, 0.05)
    if band_type == "peak":
        return (s * s + s * A / q + 1) / (s * s + s / (A * q) + 1)
    if band_type == "lowshelf":
        return A * (s * s + np.sqrt(A) / q * s + A) / (A * s * s + np.sqrt(A) / q * s + 1)
    if band_type == "highshelf":
        return A * (A * s * s + np.sqrt(A) / q * s + 1) / (s * s + np.sqrt(A) / q * s + A)
    if band_type == "highpass":
        return s * s / (s * s + s / q + 1)
    if band_type == "lowpass":
        return 1 / (s * s + s / q + 1)
    raise ValueError(f"unknown band type: {band_type}")


def coeffs(band_type: str, freq: float, gain_db: float, q: float, fs: float):
    """Return normalised (b0, b1, b2, a1, a2), magnitude-matched to the analog prototype.

    Poles are mapped exactly (z = e^{sT}); the numerator is solved so the magnitude equals the
    analog one at DC, at Nyquist and at the band frequency (M. Vicanek, "Matched Second Order
    Digital Filters", 2016). Unlike the bilinear RBJ design, the curve near the top of the audio
    band is then nearly the same at 44.1, 48 and 96 kHz.
    """
    analog_response(band_type, 1000.0, gain_db, q, [1.0])  # validates the type
    f0 = float(np.clip(freq, 1.0, 0.49 * fs))
    A = 10.0 ** (gain_db / 40.0)
    q = max(q, 0.05)
    fp, qp = {"peak": (f0, A * q), "lowshelf": (f0 / np.sqrt(A), q), "highshelf": (f0 * np.sqrt(A), q)}.get(band_type, (f0, q))

    w = 2.0 * np.pi * fp / fs
    zeta = 1.0 / (2.0 * qp)
    if zeta < 1.0:
        a1 = -2.0 * np.exp(-zeta * w) * np.cos(w * np.sqrt(1.0 - zeta * zeta))
    else:
        r = np.sqrt(zeta * zeta - 1.0)
        a1 = -(np.exp(w * (-zeta + r)) + np.exp(w * (-zeta - r)))
    a2 = np.exp(-2.0 * zeta * w)

    def mag2(f):
        return float(np.abs(analog_response(band_type, f0, gain_db, q, [f]))[0] ** 2)

    A0, A1, A2 = (1 + a1 + a2) ** 2, (1 - a1 + a2) ** 2, -4.0 * a2
    fm = min(f0, 0.4 * fs)
    p1 = np.sin(np.pi * fm / fs) ** 2
    p0 = 1.0 - p1
    p2 = 4.0 * p0 * p1
    B0 = mag2(1e-9 * f0) * A0
    B1 = mag2(fs / 2.0) * A1
    B2 = (mag2(fm) * (A0 * p0 + A1 * p1 + A2 * p2) - B0 * p0 - B1 * p1) / p2
    s0, s1 = np.sqrt(B0), np.sqrt(B1)
    W = 0.5 * (s0 + s1)
    b0 = 0.5 * (W + np.sqrt(max(W * W + B2, 0.0)))
    b1 = 0.5 * (s0 - s1)
    b2 = -B2 / (4.0 * b0)
    return (b0, b1, b2, a1, a2)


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
