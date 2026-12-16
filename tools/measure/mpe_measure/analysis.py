"""Deconvolution, gating, smoothing and relative response."""

from __future__ import annotations

from pathlib import Path

import numpy as np
from scipy.signal import fftconvolve


def default_freqs(n: int = 240, f1: float = 20.0, f2: float = 20000.0) -> np.ndarray:
    return np.geomspace(f1, f2, n)


def impulse_response(recording: np.ndarray, inverse: np.ndarray, fs: int,
                     gate_ms: float = 5.0, pre_ms: float = 1.0) -> np.ndarray:
    """Deconvolve and gate around the main peak.

    gate_ms sets how much of the response is kept after the peak. Shorter
    gates remove more room reflections but lose low-frequency resolution:
    the response is only trustworthy above about 1000 / gate_ms Hz.
    """
    if recording.ndim > 1:
        recording = recording[:, 0]
    ir = fftconvolve(recording, inverse)
    peak = int(np.argmax(np.abs(ir)))
    pre = int(pre_ms * fs / 1000)
    post = int(gate_ms * fs / 1000)
    start = max(0, peak - pre)
    seg = ir[start:peak + post].copy()

    # Half-Hann fades at both ends.
    fade_in = peak - start
    if fade_in > 0:
        seg[:fade_in] *= 0.5 - 0.5 * np.cos(np.linspace(0, np.pi, fade_in))
    fade_out = max(1, post // 4)
    seg[-fade_out:] *= 0.5 + 0.5 * np.cos(np.linspace(0, np.pi, fade_out))
    return seg


def magnitude_db(ir: np.ndarray, fs: int, freqs: np.ndarray, nfft: int | None = None) -> np.ndarray:
    nfft = nfft or max(1 << 16, 1 << int(np.ceil(np.log2(len(ir)))))
    spec = np.abs(np.fft.rfft(ir, nfft))
    bins = np.fft.rfftfreq(nfft, 1 / fs)
    return 20 * np.log10(np.maximum(np.interp(freqs, bins, spec), 1e-12))


def smooth_fractional_octave(freqs: np.ndarray, db: np.ndarray, fraction: float = 6.0) -> np.ndarray:
    """Power-average over a 1/fraction-octave window around each point."""
    power = 10 ** (np.asarray(db) / 10)
    out = np.empty_like(power)
    half = 2 ** (1 / (2 * fraction))
    for i, f in enumerate(freqs):
        mask = (freqs >= f / half) & (freqs <= f * half)
        out[i] = power[mask].mean()
    return 10 * np.log10(out)


def load_calibration(path: str | Path, freqs: np.ndarray) -> np.ndarray:
    """Read a reference-mic calibration file ('freq dB' per line, header lines ignored)."""
    pts = []
    for line in Path(path).read_text(encoding="utf-8", errors="replace").splitlines():
        parts = line.replace(",", " ").replace(";", " ").split()
        if len(parts) < 2:
            continue
        try:
            pts.append((float(parts[0]), float(parts[1])))
        except ValueError:
            continue
    if not pts:
        raise ValueError(f"no calibration points in {path}")
    cal = np.array(sorted(pts))
    return np.interp(np.log(freqs), np.log(cal[:, 0]), cal[:, 1])


def normalise(freqs: np.ndarray, db: np.ndarray, lo: float = 500.0, hi: float = 2000.0) -> np.ndarray:
    """Shift so the 500 Hz - 2 kHz average is 0 dB (profiles describe colour, not sensitivity)."""
    mask = (freqs >= lo) & (freqs <= hi)
    return db - db[mask].mean()


def relative_response(test_ir: np.ndarray, ref_ir: np.ndarray, fs: int, freqs: np.ndarray,
                      calibration_db: np.ndarray | None = None, smoothing: float = 6.0) -> np.ndarray:
    """Test mic response with the speaker removed, using the reference mic recording."""
    test = magnitude_db(test_ir, fs, freqs)
    ref = magnitude_db(ref_ir, fs, freqs)
    if calibration_db is not None:
        ref = ref - calibration_db
    rel = smooth_fractional_octave(freqs, test - ref, smoothing)
    return normalise(freqs, rel)
