"""Check how close a profile is to a reference curve, or an emulated recording to a real one."""

from __future__ import annotations

import csv
from pathlib import Path

import numpy as np

from . import analysis, rbj

THIRD_OCTAVES = np.array([25, 31.5, 40, 50, 63, 80, 100, 125, 160, 200, 250, 315, 400, 500, 630, 800, 1000,
                          1250, 1600, 2000, 2500, 3150, 4000, 5000, 6300, 8000, 10000, 12500, 16000])


def read_curve(path: str | Path) -> tuple[np.ndarray, np.ndarray]:
    """Read a 'freq_hz,db' CSV. Lines starting with # are comments."""
    lines = [l for l in Path(path).read_text(encoding="utf-8").splitlines() if l.strip() and not l.startswith("#")]
    rows = list(csv.DictReader(lines))
    return (np.array([float(r["freq_hz"]) for r in rows]), np.array([float(r["db"]) for r in rows]))


def profile_vs_curve(profile: dict, freqs: np.ndarray, curve_db: np.ndarray, fs: float = 48000.0,
                     f_lo: float = 25.0, f_hi: float = 18000.0) -> dict:
    """Deviation between a profile's EQ bands and a reference curve (both normalised at 500 Hz-2 kHz)."""
    model = analysis.normalise(freqs, rbj.cascade_db(profile.get("bands", []), freqs, fs))
    ref = analysis.normalise(freqs, curve_db)
    mask = (freqs >= f_lo) & (freqs <= f_hi)
    diff = model - ref
    return {
        "freqs": freqs[mask], "model": model[mask], "reference": ref[mask], "diff": diff[mask],
        "rms_db": float(np.sqrt(np.mean(diff[mask] ** 2))),
        "max_db": float(np.max(np.abs(diff[mask]))),
    }


def third_octave_spectrum(x: np.ndarray, fs: int) -> tuple[np.ndarray, np.ndarray]:
    """Long-term average spectrum in 1/3-octave bands (dB)."""
    from scipy.signal import welch

    if x.ndim > 1:
        x = x.mean(axis=1)
    f, pxx = welch(x, fs=fs, nperseg=8192)
    out = []
    for fc in THIRD_OCTAVES:
        lo, hi = fc / 2 ** (1 / 6), fc * 2 ** (1 / 6)
        m = (f >= lo) & (f < hi)
        out.append(10 * np.log10(pxx[m].sum() + 1e-20))
    return THIRD_OCTAVES.copy(), np.array(out)


def recordings(emulated: np.ndarray, real: np.ndarray, fs: int, f_lo: float = 63.0, f_hi: float = 12500.0) -> dict:
    """Compare tonal balance of an emulated take with a real take of the same performance."""
    f, a = third_octave_spectrum(emulated, fs)
    _, b = third_octave_spectrum(real, fs)
    a = analysis.normalise(f, a)
    b = analysis.normalise(f, b)
    mask = (f >= f_lo) & (f <= f_hi)
    diff = a - b
    return {
        "freqs": f[mask], "emulated": a[mask], "real": b[mask], "diff": diff[mask],
        "rms_db": float(np.sqrt(np.mean(diff[mask] ** 2))),
        "max_db": float(np.max(np.abs(diff[mask]))),
    }


def ltas(x: np.ndarray, fs: int, centres: np.ndarray, fraction: float = 6.0) -> np.ndarray:
    """Long-term average spectrum (dB) at the given centre frequencies, 1/fraction-octave wide."""
    from scipy.signal import welch

    if x.ndim > 1:
        x = x.mean(axis=1)
    f, pxx = welch(x, fs=fs, nperseg=min(16384, len(x)))
    half = 2 ** (1 / (2 * fraction))
    out = []
    for c in centres:
        band = pxx[(f >= c / half) & (f < c * half)]
        # A band narrower than the FFT resolution has no bins: report NaN instead of warning.
        out.append(10 * np.log10(band.mean() + 1e-30) if band.size else np.nan)
    return np.array(out)


def derive_curve(anchor_freqs: np.ndarray, anchor_db: np.ndarray, pairs: list[tuple[np.ndarray, np.ndarray, int]],
                 f_lo: float = 150.0, f_hi: float = 14000.0, max_db: float = 6.0):
    """Estimate a mic's response from recordings made with it and with a mic of known response.

    pairs: (take with the unknown mic, take with the anchor mic, sample rate). Each pair should be the
    same source in the same position, ideally the same performance recorded at the same time.
    Returns (freqs, curve_db, take_spread_db). Outside f_lo..f_hi, where a voice has too little
    energy for a reliable estimate, the difference fades to 0 (the anchor's response is used).
    """
    centres = np.geomspace(20, 20000, 121)
    diffs = []
    for unknown, anchor, fs in pairs:
        d = analysis.normalise(centres, ltas(unknown, fs, centres)) - analysis.normalise(centres, ltas(anchor, fs, centres))
        diffs.append(d)
    diffs = np.array(diffs)
    # Bands with no energy in a take (e.g. below a voice's range) give NaN; they are faded out below anyway.
    diffs = np.where(np.isfinite(diffs), diffs, 0.0)
    mean = diffs.mean(axis=0)
    spread = float(np.sqrt(np.mean(diffs.std(axis=0)[(centres >= f_lo) & (centres <= f_hi)] ** 2))) if len(diffs) > 1 else float("nan")

    # 1/3-octave smoothing in dB, then fade outside the trusted band.
    sm = np.array([mean[(centres >= c / 2 ** (1 / 6)) & (centres <= c * 2 ** (1 / 6))].mean() for c in centres])
    w = np.clip(np.minimum(np.log2(centres / (f_lo / 2)), np.log2((f_hi * 1.5) / centres)), 0, 1)
    sm = np.clip(sm * w, -max_db, max_db)

    base = np.interp(np.log(centres), np.log(anchor_freqs), anchor_db)
    return centres, analysis.normalise(centres, base + sm), spread
