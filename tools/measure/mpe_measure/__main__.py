"""Command line: python -m mpe_measure <command> ...

  sweep    write a sweep WAV to play, plus its inverse filter
  analyze  turn recordings of the sweep into a response curve (CSV)
  fit      fit EQ bands to a response curve and write a profile JSON
"""

from __future__ import annotations

import argparse
import csv
import sys

import numpy as np
from scipy.io import wavfile

from . import analysis, fit, profile, rbj, sweep


def _read_wav(path: str) -> tuple[int, np.ndarray]:
    fs, data = wavfile.read(path)
    if data.dtype.kind == "i":
        data = data.astype(np.float64) / np.iinfo(data.dtype).max
    return fs, data.astype(np.float64)


def cmd_sweep(a) -> int:
    s, inv = sweep.exponential_sweep(a.fs, a.f1, a.f2, a.duration)
    wavfile.write(a.out, a.fs, sweep.with_silence(s, a.fs).astype(np.float32))
    np.save(a.inverse, inv)
    print(f"Wrote {a.out} ({a.duration:.0f} s sweep, {a.fs} Hz) and inverse filter {a.inverse}")
    return 0


def cmd_analyze(a) -> int:
    inv = np.load(a.inverse)
    fs_t, test = _read_wav(a.test)
    fs_r, ref = _read_wav(a.reference)
    if fs_t != fs_r:
        print("Test and reference recordings must have the same sample rate", file=sys.stderr)
        return 1
    freqs = analysis.default_freqs()
    cal = analysis.load_calibration(a.calibration, freqs) if a.calibration else None
    test_ir = analysis.impulse_response(test, inv, fs_t, gate_ms=a.gate_ms)
    ref_ir = analysis.impulse_response(ref, inv, fs_t, gate_ms=a.gate_ms)
    rel = analysis.relative_response(test_ir, ref_ir, fs_t, freqs, cal, a.smoothing)
    with open(a.out, "w", newline="") as fh:
        w = csv.writer(fh)
        w.writerow(["freq_hz", "db"])
        for f, d in zip(freqs, rel):
            w.writerow([f"{f:.2f}", f"{d:.3f}"])
    print(f"Wrote {a.out}. Trust it above about {1000 / a.gate_ms:.0f} Hz (gate {a.gate_ms} ms).")
    return 0


def cmd_fit(a) -> int:
    rows = list(csv.DictReader(open(a.curve)))
    freqs = np.array([float(r["freq_hz"]) for r in rows])
    db = np.array([float(r["db"]) for r in rows])
    bands, rms = fit.fit_bands(freqs, db, n_peaks=a.peaks, f_lo=a.f_lo, f_hi=a.f_hi)
    prof = profile.make_profile(a.kind, a.name, bands, a.description, a.gradient, a.tube, a.asymmetry,
                                notes={"curve": a.curve, "fitRmsDb": round(rms, 3)}, inspired_by=a.inspired_by)
    profile.write_profile(prof, a.out)
    print(f"Wrote {a.out}: {len(bands)} bands, fit error {rms:.2f} dB RMS")
    if a.verbose:
        check = rbj.cascade_db(bands, freqs, fit.FIT_FS)
        for f, d, c in zip(freqs[::20], db[::20], check[::20]):
            print(f"  {f:8.0f} Hz  measured {d:+6.2f}  fitted {c:+6.2f}")
    return 0


def main(argv=None) -> int:
    p = argparse.ArgumentParser(prog="mpe_measure", description=__doc__,
                                formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd", required=True)

    s = sub.add_parser("sweep", help="write a sweep WAV and its inverse filter")
    s.add_argument("--out", default="sweep.wav")
    s.add_argument("--inverse", default="sweep_inverse.npy")
    s.add_argument("--fs", type=int, default=48000)
    s.add_argument("--f1", type=float, default=20.0)
    s.add_argument("--f2", type=float, default=20000.0)
    s.add_argument("--duration", type=float, default=10.0)
    s.set_defaults(func=cmd_sweep)

    an = sub.add_parser("analyze", help="recordings -> response curve CSV")
    an.add_argument("--inverse", default="sweep_inverse.npy")
    an.add_argument("--test", required=True, help="recording made with the mic being profiled")
    an.add_argument("--reference", required=True, help="same position, recorded with the reference mic")
    an.add_argument("--calibration", help="reference mic calibration file (freq dB)")
    an.add_argument("--gate-ms", type=float, default=5.0)
    an.add_argument("--smoothing", type=float, default=6.0, help="1/N octave")
    an.add_argument("--out", default="curve.csv")
    an.set_defaults(func=cmd_analyze)

    f = sub.add_parser("fit", help="response curve -> profile JSON")
    f.add_argument("--curve", required=True)
    f.add_argument("--kind", choices=["source", "target"], required=True)
    f.add_argument("--name", required=True)
    f.add_argument("--description", default="")
    f.add_argument("--inspired-by", default="", help="original mic, only used descriptively")
    f.add_argument("--gradient", type=float, default=0.5, help="0 omni, 0.5 cardioid, 1 figure-8")
    f.add_argument("--tube", action="store_true")
    f.add_argument("--asymmetry", type=float, default=0.0)
    f.add_argument("--peaks", type=int, default=4)
    f.add_argument("--f-lo", type=float, default=30.0)
    f.add_argument("--f-hi", type=float, default=16000.0)
    f.add_argument("--out", required=True)
    f.add_argument("-v", "--verbose", action="store_true")
    f.set_defaults(func=cmd_fit)

    a = p.parse_args(argv)
    return a.func(a)


if __name__ == "__main__":
    raise SystemExit(main())
