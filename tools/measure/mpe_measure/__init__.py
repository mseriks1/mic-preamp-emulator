"""Measurement tools for Mic Preamp Emulator profiles.

Pipeline: generate a log sine sweep -> play it through a speaker and record it
with the test mic and a calibrated reference mic -> deconvolve to impulse
responses -> relative magnitude response -> fit EQ bands -> profile JSON.
"""

__version__ = "0.1.0"
