#!/bin/sh
# Builds the loader and the apps, and refreshes the ready-to-copy card/ folder.
# Needs the fr30-elf toolchain with the fix in toolchain/, and Python 3.
set -e
cd "$(dirname "$0")"
sh loader/build.sh
sh apps/peaking/build.sh
mkdir -p card/D700MOD card/APPS/PEAKING card/LOGS apps/hello/build apps/launcher/build
python3 sdk/mkapp.py apps/launcher/build/D700APP.BIN apps/launcher/launcher.c --launcher
cp apps/launcher/build/D700APP.BIN card/D700MOD/D700APP.BIN
cp apps/launcher/APPS.TXT card/APPS/APPS.TXT
cp apps/peaking/build/PEAKING.BIN apps/peaking/PEAKING.TXT card/APPS/PEAKING/
# hello is an example: not on the card
python3 sdk/mkapp.py apps/hello/build/HELLO.BIN apps/hello/hello.c
( cd card && find D700MOD APPS LOGS -type f | LC_ALL=C sort | xargs sha256sum > SHA256SUMS.txt )
cat card/SHA256SUMS.txt
