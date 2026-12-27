# SPDX-License-Identifier: GPL-3.0-only
"""The start screen, HOME, and the QR code after five seconds (needs build/host/fm1x: tests/run_host.sh makes it)"""
import re
import subprocess
from pathlib import Path
R = Path(__file__).resolve().parents[1]
O = R / "build/host"
SCRIPT = """500 shot
2900 shot
3000 btn 5
3200 shot
3300 btndown 8
4000 shot
8200 shot
8400 shot
8500 btnup 8
9000 shot
9100 btn 5
9300 shot
9400 end
"""
(O / "home.txt").write_text(SCRIPT)
subprocess.run([O / "fm1x", O / "home", O / "home.txt"], check=True, capture_output=True)
S = {t: (O / f"home-{t}.ppm").read_bytes() for t in (500, 2900, 3200, 4000, 8200, 8400, 9000, 9300)}
def px(t, x, y): i = len(S[t]) - 240 * 240 * 3 + (y * 240 + x) * 3; return S[t][i:i + 3]
rows = [int(x, 16) for x in re.findall(r"0x([0-9A-F]{8})u", (R / "firmware/src/fm1x_ui.h").read_text().split("QR[QR_N] = {")[1].split("};")[0])]
qr = all((px(8400, 49 + 5 * c, 75 + 5 * r) == b"\0\0\0") == bool(rows[r] >> c & 1) for r in range(29) for c in range(29))
checks = {"the start screen goes by itself": S[500] != S[2900], "HOME goes back to the play page": S[4000] == S[2900],
          "no code before five seconds": S[8200] == S[2900], "the code after five seconds": S[8400] != S[2900] and qr and len(rows) == 29,
          "it stays when HOME is let go": S[9000] == S[8400], "a button closes it": S[9300] == S[2900]}
for k, v in checks.items(): print("  ", "ok  " if v else "FAIL", k)
raise SystemExit(not all(checks.values()))
