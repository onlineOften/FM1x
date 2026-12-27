#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Writes firmware/src/fm1x_tables.h: every constant the engine needs (the chip has no FPU)."""
import math
from pathlib import Path
FS, CTL = 44100.0, 32
def arr(t, n, v):
    s = f"static const {t} {n}[{len(v)}] = {{\n"
    for i in range(0, len(v), 10): s += "    " + ", ".join(str(int(x)) for x in v[i:i+10]) + ",\n"
    return s + "};\n"
o = "/* SPDX-License-Identifier: GPL-3.0-only */\n/* made by tools/gen_tables.py: do not edit */\n#pragma once\n"
f = lambda n: 440.0 * 2 ** ((n - 69) / 12)
o += "/* phase step of MIDI note n */\n" + arr("uint32_t", "T_INC", [min(round(f(n) * 2**32 / FS), 2**30) for n in range(141)])
o += "/* tan(pi fc / fs) in Q20, fc = MIDI note n (up to 16.7 kHz) */\n" + arr("int32_t", "T_G", [round(math.tan(math.pi * f(n) / FS) * 2**20) for n in range(134)])
o += "/* one-pole coefficient in Q15, fc = MIDI note n */\n" + arr("int32_t", "T_P1", [round((1 - math.exp(-2 * math.pi * min(f(n), 20000) / FS)) * 32768) for n in range(141)])
tk = FS / CTL
o += "/* attack: step per control tick, Q24 */\n" + arr("int32_t", "T_ATK", [min(2**24, round(2**24 / max(1, 0.0008 * (10000 ** (i / 127)) * tk))) for i in range(128)])
o += "/* decay, release: share of the way per control tick, Q24 (time constants 1.5 ms .. 9 s) */\n" + arr("int32_t", "T_DEC", [round(2**24 * (1 - math.exp(-1 / (0.0015 * (6000 ** (i / 127)) * tk)))) for i in range(128)])
o += "/* LFO: phase step per control tick, 0.04 .. 40 Hz */\n" + arr("uint32_t", "T_LFO", [round(0.04 * 1000 ** (i / 127) * 2**32 / tk) for i in range(128)])
o += "/* sine, Q15, one cycle in 512 */\n" + arr("int16_t", "T_SIN", [round(32767 * math.sin(2 * math.pi * i / 512)) for i in range(513)])
Path(__file__).resolve().parents[1].joinpath("firmware/src/fm1x_tables.h").write_text(o)
