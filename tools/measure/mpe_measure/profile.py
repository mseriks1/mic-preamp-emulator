"""Build and write profile JSON in the format the plugin reads (profiles/*/*.json)."""

from __future__ import annotations

import json
from pathlib import Path


def make_profile(kind: str, name: str, bands: list[dict], description: str = "",
                 gradient_factor: float = 0.5, has_tube: bool = False, amp_asymmetry: float = 0.0,
                 measured: bool = True, notes: dict | None = None, inspired_by: str = "") -> dict:
    if kind not in ("source", "target"):
        raise ValueError("kind must be 'source' or 'target'")
    profile = {
        "format": 1,
        "kind": kind,
        "name": name,
        "inspiredBy": inspired_by,
        "description": description,
        "basis": "measured" if measured else "estimate",
        "measured": measured,
        "gradientFactor": gradient_factor,
        "bands": bands,
    }
    if kind == "target":
        profile["hasTube"] = has_tube
        profile["ampAsymmetry"] = amp_asymmetry
    if notes:
        profile["measurement"] = notes
    return profile


def write_profile(profile: dict, path: str | Path) -> None:
    Path(path).write_text(json.dumps(profile, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
