#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Run FM1x on this computer (tests/host.c): OUT.wav and the screens.   tests/run_host.sh [script] [out]
set -e
cd "$(dirname "$0")/.."
mkdir -p build/host
OUT="${2:-build/host/fm1x}"
cc -O2 -Wall -Wno-unused-function -DDINGHY_HOST -DAPP_VER="\"${APP_VER:-dev}\"" -Ifirmware/hal -Ifirmware/src -Ifirmware/gen -o build/host/fm1x firmware/src/fm1x.c
build/host/fm1x "$OUT" ${1:+"$1"}
