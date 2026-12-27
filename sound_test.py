# SPDX-License-Identifier: GPL-3.0-only
"""Every factory sound plays, does not clip and ends; the plain saw is in tune. Needs numpy"""
import subprocess
import wave
from pathlib import Path
import numpy as np
O = Path(__file__).resolve().parents[1] / "build/host"
def play(lines):
    (O / "sound.txt").write_text("\n".join(lines) + "\n")
    subprocess.run([O / "fm1x", O / "sound", O / "sound.txt"], check=True, capture_output=True)
    w = wave.open(str(O / "sound.wav"))
    return np.frombuffer(w.readframes(w.getnframes()), np.int16).reshape(-1, 2).astype(float)
bad = 0
for p in range(32):
    a = play([f"100 midi 0xC0 {p} 0"] + [f"300 midi 0x90 {n} 100" for n in (48, 55, 60, 64)] + [f"2500 midi 0x80 {n} 0" for n in (48, 55, 60, 64)] + ["16000 end"])
    peak, tail = abs(a).max(), abs(a[-11025:]).max()
    if not 1500 < peak < 32700 or tail > 60: bad += 1; print("   FAIL sound", p, "peak", peak, "tail", tail)
print("   32 sounds:", bad, "bad")
a = play(["100 midi 0xC0 32 0", "200 midi 0x90 69 100", "2600 end"])[22050:105840, 0]
f = abs(np.fft.rfft(a * np.hanning(len(a)), 2 ** 19))[:60000].argmax() * 44100 / 2 ** 19
print(f"   A4 is {f:.2f} Hz")
raise SystemExit(int(bool(bad) or abs(f - 440) > .5))
