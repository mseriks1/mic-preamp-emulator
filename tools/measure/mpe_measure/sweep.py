"""Exponential sine sweep (Farina) and its inverse filter."""

from __future__ import annotations

import numpy as np


def exponential_sweep(fs: int = 48000, f1: float = 20.0, f2: float = 20000.0, duration: float = 10.0,
                      fade: float = 0.05, amplitude: float = 0.5):
    """Return (sweep, inverse_filter).

    Convolving a recording of the sweep with the inverse filter gives the
    system's impulse response. Harmonic distortion ends up before the main
    impulse, so gating removes it.
    """
    n = int(round(duration * fs))
    t = np.arange(n) / fs
    rate = np.log(f2 / f1)
    sweep = np.sin(2 * np.pi * f1 * duration / rate * (np.exp(t * rate / duration) - 1.0))

    nf = max(1, int(fade * fs))
    window = np.ones(n)
    window[:nf] = 0.5 - 0.5 * np.cos(np.linspace(0, np.pi, nf))
    window[-nf:] = 0.5 + 0.5 * np.cos(np.linspace(0, np.pi, nf))
    sweep *= window * amplitude

    # Inverse: time-reversed sweep with -6 dB/octave envelope to undo the
    # sweep's pink energy distribution.
    envelope = np.exp(-t * rate / duration)
    inverse = sweep[::-1] * envelope
    # Normalise so sweep * inverse has unit gain at the band centre.
    from scipy.signal import fftconvolve

    ir = fftconvolve(sweep, inverse)
    spectrum = np.abs(np.fft.rfft(ir))
    freqs = np.fft.rfftfreq(len(ir), 1 / fs)
    centre = np.sqrt(f1 * f2)
    inverse /= spectrum[np.argmin(np.abs(freqs - centre))]
    return sweep, inverse


def with_silence(sweep: np.ndarray, fs: int, pre: float = 1.0, post: float = 2.0) -> np.ndarray:
    return np.concatenate([np.zeros(int(pre * fs)), sweep, np.zeros(int(post * fs))])
