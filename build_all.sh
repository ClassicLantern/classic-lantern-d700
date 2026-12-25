#!/bin/sh
# Builds the loader and the apps, and refreshes the ready-to-copy card/ folder.
# Needs the fr30-elf toolchain with the fix in toolchain/, and Python 3.
set -e
cd "$(dirname "$0")"
sh loader/build.sh
sh apps/peaking/build.sh
mkdir -p card/D700MOD card/LOGS apps/hello/build
cp apps/peaking/build/D700APP.BIN card/D700MOD/D700APP.BIN
cp apps/peaking/PEAKING.TXT card/D700MOD/PEAKING.TXT
# hello is an example: not on the card
python3 sdk/mkapp.py apps/hello/build/D700APP.BIN apps/hello/hello.c
( cd card && find D700MOD LOGS -type f | LC_ALL=C sort | xargs sha256sum > SHA256SUMS.txt )
cat card/SHA256SUMS.txt
