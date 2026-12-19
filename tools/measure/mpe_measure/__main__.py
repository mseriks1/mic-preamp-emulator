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

import json

from . import analysis, compare, fit, profile, rbj, sweep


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
    freqs, db = compare.read_curve(a.curve)
    bands, rms = fit.fit_bands(freqs, db, n_peaks=a.peaks, f_lo=a.f_lo, f_hi=a.f_hi)
    source = {"curve": a.curve, "fitRmsDb": round(rms, 3)}
    if a.source:
        source["reference"] = a.source
    if a.update:
        # Keep everything in the existing profile except the curve itself.
        prof = json.loads(open(a.update, encoding="utf-8").read())
        prof["bands"] = bands
        prof["basis"] = a.basis
        prof["measured"] = a.basis == "measured"
        prof.pop("measurement", None)
        prof["source"] = source
    else:
        if not (a.kind and a.name):
            print("--kind and --name are required without --update", file=sys.stderr)
            return 1
        prof = profile.make_profile(a.kind, a.name, bands, a.description, a.gradient, a.tube, a.asymmetry,
                                    measured=a.basis == "measured", inspired_by=a.inspired_by)
        prof["basis"] = a.basis
        prof["source"] = source
    profile.write_profile(prof, a.out or a.update)
    print(f"Wrote {a.out or a.update}: {len(bands)} bands, fit error {rms:.2f} dB RMS")
    if a.verbose:
        check = rbj.cascade_db(bands, freqs, fit.FIT_FS)
        for f, d, c in zip(freqs[::20], db[::20], check[::20]):
            print(f"  {f:8.0f} Hz  measured {d:+6.2f}  fitted {c:+6.2f}")
    return 0


def _print_table(cols, rows):
    print("  ".join(f"{c:>9}" for c in cols))
    for r in rows:
        print("  ".join(f"{v:9.1f}" if i == 0 else f"{v:+9.2f}" for i, v in enumerate(r)))


def cmd_compare(a) -> int:
    prof = json.loads(open(a.profile, encoding="utf-8").read())
    freqs, db = compare.read_curve(a.curve)
    r = compare.profile_vs_curve(prof, freqs, db)
    step = max(1, len(r["freqs"]) // 24)
    _print_table(["Hz", "profile", "curve", "diff"],
                 list(zip(r["freqs"][::step], r["model"][::step], r["reference"][::step], r["diff"][::step])))
    ok = r["rms_db"] <= a.tolerance
    print(f"{prof.get('name')}: {r['rms_db']:.2f} dB RMS, max {r['max_db']:.2f} dB "
          f"({'OK' if ok else 'OVER'} tolerance {a.tolerance} dB RMS)")
    return 0 if ok else 2


def cmd_compare_recordings(a) -> int:
    fs_e, emu = _read_wav(a.emulated)
    fs_r, real = _read_wav(a.real)
    if fs_e != fs_r:
        print("Both recordings must have the same sample rate", file=sys.stderr)
        return 1
    r = compare.recordings(emu, real, fs_e)
    _print_table(["Hz", "emulated", "real", "diff"], list(zip(r["freqs"], r["emulated"], r["real"], r["diff"])))
    print(f"Tonal difference: {r['rms_db']:.2f} dB RMS, max {r['max_db']:.2f} dB (1/3 octave, 63 Hz-12.5 kHz)")
    print("Rough guide: under 1 dB RMS is very close, 1-2 dB is close, over 3 dB is clearly different.")
    return 0


def cmd_derive(a) -> int:
    if len(a.recordings) != len(a.anchor_recordings):
        print("Give one anchor recording per recording", file=sys.stderr)
        return 1
    pairs = []
    for u, r in zip(a.recordings, a.anchor_recordings):
        fs_u, xu = _read_wav(u)
        fs_r, xr = _read_wav(r)
        if fs_u != fs_r:
            print(f"Sample rates differ: {u} / {r}", file=sys.stderr)
            return 1
        pairs.append((xu, xr, fs_u))
    af, adb = compare.read_curve(a.anchor_curve)
    freqs, curve, spread = compare.derive_curve(af, adb, pairs, a.f_lo, a.f_hi)
    anchor_head = [l for l in open(a.anchor_curve, encoding="utf-8") if l.startswith("#")]
    with open(a.out, "w", encoding="utf-8") as fh:
        fh.write(f"# {a.title}\n")
        fh.write(f"# Derived from {len(pairs)} recording pair(s) against an anchor mic with a known curve: {a.anchor_curve}\n")
        for line in anchor_head[:3]:
            fh.write("# anchor " + line[1:].lstrip())
        fh.write(f"# Recordings: {a.note}\n" if a.note else "")
        fh.write(f"# Trusted band {a.f_lo:.0f}-{a.f_hi:.0f} Hz; outside it the anchor's response is used.\n")
        fh.write(f"# Spread between takes: {spread:.2f} dB RMS (uncertainty of this curve is of that order).\n")
        fh.write("freq_hz,db\n")
        for f, d in zip(freqs, curve):
            fh.write(f"{f:.1f},{d:.2f}\n")
    print(f"Wrote {a.out} (take spread {spread:.2f} dB RMS)")
    return 0


def cmd_profile(a) -> int:
    """analyze + fit in one step: recordings -> profile."""
    curve = a.out.rsplit(".", 1)[0] + ".curve.csv"
    rc = cmd_analyze(argparse.Namespace(inverse=a.inverse, test=a.test, reference=a.reference,
                                        calibration=a.calibration, gate_ms=a.gate_ms, smoothing=6.0, out=curve))
    if rc:
        return rc
    return cmd_fit(argparse.Namespace(curve=curve, kind=a.kind, name=a.name, description=a.description,
                                      gradient=a.gradient, tube=a.tube, asymmetry=a.asymmetry, peaks=6,
                                      f_lo=1000 / a.gate_ms, f_hi=18000.0, out=a.out, verbose=False,
                                      update=a.update, basis="measured", source=a.source,
                                      inspired_by=a.inspired_by))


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
    f.add_argument("--kind", choices=["source", "target"])
    f.add_argument("--name")
    f.add_argument("--update", help="existing profile JSON: replace its curve, keep name and character")
    f.add_argument("--basis", choices=["estimate", "published", "derived", "measured"], default="measured")
    f.add_argument("--source", default="", help="where the curve comes from (URL or note)")
    f.add_argument("--description", default="")
    f.add_argument("--inspired-by", default="", help="original mic, only used descriptively")
    f.add_argument("--gradient", type=float, default=0.5, help="0 omni, 0.5 cardioid, 1 figure-8")
    f.add_argument("--tube", action="store_true")
    f.add_argument("--asymmetry", type=float, default=0.0)
    f.add_argument("--peaks", type=int, default=4)
    f.add_argument("--f-lo", type=float, default=30.0)
    f.add_argument("--f-hi", type=float, default=16000.0)
    f.add_argument("--out")
    f.add_argument("-v", "--verbose", action="store_true")
    f.set_defaults(func=cmd_fit)

    c = sub.add_parser("compare", help="profile vs reference curve (published or measured)")
    c.add_argument("--profile", required=True)
    c.add_argument("--curve", required=True)
    c.add_argument("--tolerance", type=float, default=0.5, help="max RMS deviation in dB")
    c.set_defaults(func=cmd_compare)

    cr = sub.add_parser("compare-recordings", help="emulated take vs real take of the same performance")
    cr.add_argument("--emulated", required=True, help="source-mic track rendered through the plugin")
    cr.add_argument("--real", required=True, help="the same take recorded with the real target mic")
    cr.set_defaults(func=cmd_compare_recordings)

    pr = sub.add_parser("profile", help="recordings of the sweep -> profile JSON (analyze + fit)")
    pr.add_argument("--inverse", default="sweep_inverse.npy")
    pr.add_argument("--test", required=True)
    pr.add_argument("--reference", required=True)
    pr.add_argument("--calibration")
    pr.add_argument("--gate-ms", type=float, default=5.0)
    pr.add_argument("--kind", choices=["source", "target"])
    pr.add_argument("--name")
    pr.add_argument("--update")
    pr.add_argument("--description", default="")
    pr.add_argument("--inspired-by", default="")
    pr.add_argument("--gradient", type=float, default=0.5)
    pr.add_argument("--tube", action="store_true")
    pr.add_argument("--asymmetry", type=float, default=0.0)
    pr.add_argument("--source", default="", help="unit serial, room, date, who measured")
    pr.add_argument("--out", required=True)
    pr.set_defaults(func=cmd_profile)

    dv = sub.add_parser("derive", help="curve for a mic from recordings next to an anchor mic with a known curve")
    dv.add_argument("--anchor-curve", required=True, help="published or measured curve of the anchor mic")
    dv.add_argument("--recordings", nargs="+", required=True, help="takes with the unknown mic")
    dv.add_argument("--anchor-recordings", nargs="+", required=True, help="matching takes with the anchor mic")
    dv.add_argument("--title", required=True)
    dv.add_argument("--note", default="")
    dv.add_argument("--f-lo", type=float, default=150.0)
    dv.add_argument("--f-hi", type=float, default=14000.0)
    dv.add_argument("--out", required=True)
    dv.set_defaults(func=cmd_derive)

    a = p.parse_args(argv)
    return a.func(a)


if __name__ == "__main__":
    raise SystemExit(main())
