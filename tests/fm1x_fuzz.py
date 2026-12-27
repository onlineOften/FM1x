# SPDX-License-Identifier: GPL-3.0-only
"""Random knobs, buttons, keys and MIDI against the sanitized host build:  fm1x_fuzz.py DIR (with DIR/asan)"""
import random
import subprocess
import sys
d, bad = sys.argv[1], 0
for seed in range(14):
    r = random.Random(seed)
    lines, t = [], 100
    while t < 9000:
        t += r.randint(1, 25)
        k = r.random()
        if k < .3: lines.append(f"{t} enc {r.randrange(7)} {r.choice([-60, -9, -2, -1, 1, 2, 9, 60, 120])}")
        elif k < .45: lines.append(f"{t} btn {r.randrange(14)}")
        elif k < .6: lines.append(f"{t} keys {r.getrandbits(27) & r.getrandbits(27)}")
        elif k < .8: lines.append(f"{t} midi 0x90 {r.randrange(128)} {r.randrange(128)}")
        elif k < .95: lines.append(f"{t} midi 0xB0 {r.randrange(128)} {r.randrange(128)}")
        elif k < .98: lines.append(f"{t} midi 0xE0 {r.randrange(128)} {r.randrange(128)}")
        else: lines.append(f"{t} midi 0xC0 {r.randrange(128)} 0")
    lines += ["9100 keys 0", "9110 midi 0xB0 123 0", "9200 end"]
    open(f"{d}/fuzz.txt", "w").write("\n".join(lines) + "\n")
    p = subprocess.run([f"{d}/asan", f"{d}/fuzz", f"{d}/fuzz.txt"], capture_output=True, text=True)
    if p.returncode or "error" in p.stderr.lower():
        bad += 1
        print("seed", seed, p.stderr[:400])
print(f"14 runs, {bad} with faults")
sys.exit(bad != 0)
