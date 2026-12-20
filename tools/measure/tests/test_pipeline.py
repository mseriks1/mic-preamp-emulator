import json
from pathlib import Path

import numpy as np
import pytest

from mpe_measure import analysis, compare, fit, profile, rbj, sweep

FS = 48000
REPO = Path(__file__).resolve().parents[3]

SPEAKER = [
    {"type": "highpass", "freq": 60, "q": 0.707},
    {"type": "peak", "freq": 2500, "gain": -3.0, "q": 2.0},
    {"type": "highshelf", "freq": 12000, "gain": -4.0, "q": 0.7},
]
MIC = [
    {"type": "lowshelf", "freq": 180, "gain": 1.0, "q": 0.7},
    {"type": "peak", "freq": 2800, "gain": -1.5, "q": 1.0},
    {"type": "peak", "freq": 9500, "gain": 4.0, "q": 0.9},
    {"type": "highshelf", "freq": 15000, "gain": 1.5, "q": 0.7},
]


def with_reflection(x, delay_ms=8.0, gain=0.5):
    d = int(delay_ms * FS / 1000)
    y = x.copy()
    y[d:] += gain * x[:-d]
    return y


@pytest.fixture(scope="module")
def sweep_pair():
    s, inv = sweep.exponential_sweep(FS, duration=4.0)
    return sweep.with_silence(s, FS, 0.2, 0.5), inv


def test_peak_band_gain_at_centre():
    db = rbj.magnitude_db({"type": "peak", "freq": 1000, "gain": 6.0, "q": 1.0}, np.array([1000.0]), FS)
    assert abs(db[0] - 6.0) < 1e-6


def test_sweep_deconvolves_to_flat(sweep_pair):
    played, inv = sweep_pair
    ir = analysis.impulse_response(played, inv, FS, gate_ms=20)
    freqs = analysis.default_freqs()
    db = analysis.magnitude_db(ir, FS, freqs)
    band = (freqs > 100) & (freqs < 16000)
    db = db - db[band].mean()
    assert np.max(np.abs(db[band])) < 0.5


def test_relative_response_recovers_mic_through_room(sweep_pair):
    played, inv = sweep_pair
    ref_rec = with_reflection(rbj.apply(SPEAKER, played, FS))
    test_rec = with_reflection(rbj.apply(SPEAKER + MIC, played, FS))
    ref_ir = analysis.impulse_response(ref_rec, inv, FS, gate_ms=5)
    test_ir = analysis.impulse_response(test_rec, inv, FS, gate_ms=5)

    freqs = analysis.default_freqs()
    measured = analysis.relative_response(test_ir, ref_ir, FS, freqs)
    truth = analysis.normalise(freqs, rbj.cascade_db(MIC, freqs, FS))
    band = (freqs > 300) & (freqs < 16000)
    assert np.max(np.abs(measured[band] - truth[band])) < 1.0


def test_fit_matches_curve():
    freqs = analysis.default_freqs()
    truth = analysis.normalise(freqs, rbj.cascade_db(MIC, freqs, FS))
    bands, rms = fit.fit_bands(freqs, truth, n_peaks=4)
    assert rms < 0.3
    assert 2 <= len(bands) <= 6
    assert all(b["type"] in rbj.BAND_TYPES for b in bands)


def test_calibration_file(tmp_path):
    cal = tmp_path / "cal.txt"
    cal.write_text('"Sens Factor =-1.2dB"\n20 1.5\n1000 0.0\n20000 -2.0\n')
    freqs = np.array([20.0, 1000.0, 20000.0])
    assert np.allclose(analysis.load_calibration(cal, freqs), [1.5, 0.0, -2.0])


def test_profile_roundtrip(tmp_path):
    p = profile.make_profile("target", "Test mic", MIC, has_tube=True, amp_asymmetry=0.1)
    out = tmp_path / "p.json"
    profile.write_profile(p, out)
    loaded = json.loads(out.read_text())
    assert loaded["format"] == 1 and loaded["kind"] == "target" and loaded["hasTube"] is True


@pytest.mark.parametrize("path", sorted((REPO / "profiles").glob("*/*.json")), ids=lambda p: p.name)
def test_repo_profiles_are_valid(path):
    p = json.loads(path.read_text(encoding="utf-8"))
    assert p["format"] == 1
    assert p["kind"] == path.parent.name
    assert p["name"].isascii(), "UI text should be plain English"
    assert p["basis"] in ("estimate", "published", "derived", "measured")
    assert p["inspiredBy"]
    bands = p.get("bands", []) + p.get("preFilter", []) + p.get("postFilter", [])
    if p["kind"] == "preamp":
        assert p["shape"] in ("classA", "tube", "opAmp", "clean")
    for b in bands:
        assert b["type"] in rbj.BAND_TYPES
        assert 10 <= b["freq"] <= 30000


TARGETS = sorted((REPO / "profiles" / "target").glob("*.json"))


@pytest.mark.parametrize("path", TARGETS, ids=lambda p: p.name)
def test_target_profiles_describe_their_electronics(path):
    """High-end mics need more than EQ: amp type, transformer, max SPL and self-noise."""
    e = json.loads(path.read_text(encoding="utf-8"))["electronics"]
    assert e["amp"] in ("tube", "fet", "fet-soft", "passive")
    assert isinstance(e["transformer"], bool)
    assert e["basis"] in ("estimate", "published", "measured")
    if e["amp"] != "passive":
        assert 95 <= e["maxSplDb"] <= 160 and -5 <= e["selfNoiseDbA"] <= 35
    if e["basis"] == "published":
        assert "http" in e.get("reference", ""), "published electronics data must link to its source"


PROFILES = sorted((REPO / "profiles").glob("*/*.json"))
PUBLISHED = [p for p in PROFILES if json.loads(p.read_text(encoding="utf-8")).get("basis") in ("published", "derived", "measured")]


@pytest.mark.parametrize("path", PUBLISHED, ids=lambda p: p.name)
def test_published_profiles_match_their_source_curve(path):
    """Every profile built from a published or measured curve must cite it and match it."""
    prof = json.loads(path.read_text(encoding="utf-8"))
    curve = REPO / prof["source"]["curve"]
    assert curve.exists(), f"{path.name} cites a missing curve"
    head = [l for l in curve.read_text(encoding="utf-8").splitlines() if l.startswith("#")]
    assert any("http" in line for line in head), "curve file must say where it comes from"
    freqs, db = compare.read_curve(curve)
    r = compare.profile_vs_curve(prof, freqs, db)
    assert r["rms_db"] < 0.5 and r["max_db"] < 1.5


def test_compare_recordings_detects_tonal_difference():
    rng = np.random.default_rng(1)
    x = rng.standard_normal(FS * 4)
    same = compare.recordings(x, x, FS)
    assert same["rms_db"] < 0.01
    brighter = rbj.apply([{"type": "highshelf", "freq": 5000, "gain": 4.0, "q": 0.7}], x, FS)
    diff = compare.recordings(brighter, x, FS)
    assert diff["rms_db"] > 1.0
    assert diff["diff"][-1] > 3.0
