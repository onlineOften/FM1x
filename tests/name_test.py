# SPDX-License-Identifier: GPL-3.0-only
"""Naming and saving a sound: typed on the keys, saved, found again; HOME leaves the slot alone"""
import subprocess
from pathlib import Path
O = Path(__file__).resolve().parents[1] / "build/host"
t, L = 3000, []
def ev(s, d=40):
    global t
    L.append(f"{t} {s}"); t += d
def shot():
    global t
    t += 100; ev("shot"); return t - 40
def key(k): ev(f"keys {1 << k}"); ev("keys 0")
ev("btn 9")
for c in "TIDE": key(ord(c) - 65)
typing = shot()
ev("btn 9", 300); saved = shot()
ev("enc 6 1", 200); other = shot()
ev("enc 6 -1", 200); again = shot()
ev("btn 9"); key(23); ev("btn 8", 200); left = shot()
ev("enc 6 1", 200); ev("enc 6 -1", 200); kept = shot()
ev("end")
(O / "name.txt").write_text("\n".join(L) + "\n")
out = subprocess.run([O / "fm1x", O / "name", O / "name.txt"], check=True, capture_output=True, text=True).stdout
P = {x: (O / f"name-{x}.ppm").read_bytes() for x in (typing, saved, other, again, left, kept)}
checks = {"typing makes no notes": "MIDI out" not in out, "one write": out.count("blob 0 saved") == 1, "another slot looks different": P[other] != P[saved],
          "the sound comes back under its name": P[again] == P[saved], "HOME leaves it": P[left] == P[saved] == P[kept]}
for k, v in checks.items(): print("  ", "ok  " if v else "FAIL", k)
raise SystemExit(not all(checks.values()))
