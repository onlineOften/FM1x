#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# FM1x's tests on a computer (no hardware): sh build.sh, then sh tests/run_tests.sh. Needs AC79_SDK as the build does.
set -e
export AC79_SDK="${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}"
cd "$(dirname "$0")/.."
OUT=build/host
mkdir -p "$OUT"
CC="${CC:-cc} -O1 -Wall -Wno-unused-function"
PKG=$(ls -t build/fm1x*.fwsc 2>/dev/null | head -1)
[ -n "$PKG" ] || { echo "run sh build.sh first"; exit 1; }
fail=0
run() { echo "== $1"; shift; "$@" || { echo "   FAILED"; fail=1; }; }

python3 -c 'import json; j = json.load(open("fmhub.json")); assert 0 < len(j["what"]) <= 300 and j["kinds"]' && echo "== fmhub.json is valid"
run "the firmware on this computer, all the pages" sh tests/run_host.sh tests/scripts/screens.txt >"$OUT/screens.log"
echo "== the start screen, HOME and the QR code"; python3 tests/home_test.py || fail=1
echo "== naming and saving"; python3 tests/name_test.py || fail=1
echo "== the factory sounds and the tuning"; python3 tests/sound_test.py || fail=1
$CC -g -w -fsanitize=address,undefined -DDINGHY_HOST -DAPP_VER='"test"' -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o "$OUT/asan" firmware/src/fm1x.c
run "random knobs, buttons, keys and MIDI, with memory and overflow checks" python3 tests/fm1x_fuzz.py "$OUT"
$CC -Ifirmware/hal -Ifirmware/src -o "$OUT/backup_test" tests/backup_test.c
run "MIDI clock sync" python3 tests/clock_sync_test.py
run "backup over SysEx" "$OUT/backup_test"
$CC -o "$OUT/ota_test" tests/ota_test.c
run "update entry: this firmware can be updated again" "$OUT/ota_test" "$PKG"
head -c 60000 build/fm1x.bin > "$OUT/old_app.bin"
python3 tools/fm1pkg_make.py "$OUT/old_app.bin" build/loader/ota.bin "$OUT/old.fwsc" >/dev/null
$CC -o "$OUT/ldr_test" tests/ldr_test.c
run "update loader: another app -> this build" "$OUT/ldr_test" "$OUT/old.fwsc" "$PKG"
run "installer: install and resume" python3 tests/install_test.py
[ "$fail" = 0 ] || { echo "SOME TESTS FAILED"; exit 1; }
echo "ALL TESTS PASSED"
