"""Fit a measured response curve with a small set of EQ bands."""

from __future__ import annotations

import numpy as np
from scipy.optimize import least_squares

from . import rbj

FIT_FS = 48000.0
# The plugin runs at whatever rate the session uses. Fitting against several rates at once makes
# the optimiser prefer bands that sound the same at all of them (none hugging Nyquist).
FIT_RATES = (44100.0, 48000.0, 96000.0)


def _unpack(params: np.ndarray, layout: list[str]) -> list[dict]:
    bands, i = [], 0
    for kind in layout:
        f = float(np.exp(params[i]))
        g = float(params[i + 1])
        if kind == "peak":
            bands.append({"type": "peak", "freq": f, "gain": g, "q": float(np.exp(params[i + 2]))})
            i += 3
        else:
            bands.append({"type": kind, "freq": f, "gain": g, "q": 0.7})
            i += 2
    return bands


def _bounds(layout: list[str]):
    lo, hi = [], []
    for kind in layout:
        if kind == "lowshelf":
            lo += [np.log(30), -15]; hi += [np.log(600), 15]
        elif kind == "highshelf":
            lo += [np.log(2000), -15]; hi += [np.log(18000), 15]
        else:
            lo += [np.log(40), -15, np.log(0.3)]; hi += [np.log(18000), 15, np.log(8.0)]
    return np.array(lo), np.array(hi)


def _optimise(freqs, target, weights, layout, x0):
    def residual(p):
        bands = _unpack(p, layout)
        return np.concatenate([(rbj.cascade_db(bands, freqs, fs) - target) * weights for fs in FIT_RATES])

    lo, hi = _bounds(layout)
    x0 = np.clip(x0, lo + 1e-9, hi - 1e-9)
    return least_squares(residual, x0, bounds=(lo, hi)).x


def fit_bands(freqs: np.ndarray, target_db: np.ndarray, n_peaks: int = 4,
              f_lo: float = 30.0, f_hi: float = 16000.0) -> tuple[list[dict], float]:
    """Return (bands, rms_error_db).

    Starts with a low and a high shelf, then adds peaks one at a time where the
    remaining error is largest, re-optimising all bands after each addition.
    """
    freqs = np.asarray(freqs, dtype=float)
    mask = (freqs >= f_lo) & (freqs <= f_hi)
    f, t = freqs[mask], np.asarray(target_db, dtype=float)[mask]
    w = np.ones_like(f)

    layout = ["lowshelf", "highshelf"]
    x = np.array([np.log(120), 0.0, np.log(8000), 0.0])
    x = _optimise(f, t, w, layout, x)

    for _ in range(n_peaks):
        err = t - rbj.cascade_db(_unpack(x, layout), f, FIT_FS)
        k = int(np.argmax(np.abs(err)))
        if abs(err[k]) < 0.25:
            break
        layout.append("peak")
        x = np.concatenate([x, [np.log(f[k]), err[k], np.log(1.0)]])
        x = _optimise(f, t, w, layout, x)

    bands = _unpack(x, layout)
    # Drop bands that do almost nothing.
    bands = [b for b in bands if abs(b["gain"]) >= 0.2]
    rms = float(np.sqrt(np.mean((rbj.cascade_db(bands, f, FIT_FS) - t) ** 2)))
    for b in bands:
        b["freq"] = round(b["freq"], 1)
        b["gain"] = round(b["gain"], 2)
        b["q"] = round(b["q"], 3)
    return bands, rms
