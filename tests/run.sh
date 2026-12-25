#!/bin/sh
# run.sh patched/B700_0103.BIN CLASSPATH D600_REPOSITORY : builds and runs all the tests. Run ../build_all.sh first.   GPL-3.0-or-later
# CLASSPATH = the compiled NikonHacker emulator and its libraries. See README.md.
set -e
FW=$(realpath "$1"); CP=$2; D6=$(realpath "$3"); cd "$(dirname "$0")"; B=build; mkdir -p $B
APP=../card/APPS/PEAKING/PEAKING.BIN
python3 ../sdk/mkapp.py $B/OVERLAP.BIN overlap.c --resident 6800C000-6800D000
L="../card ../apps/hello/build/HELLO.BIN $B/OVERLAP.BIN"
javac -nowarn -cp "$CP" -d $B LoaderTest.java PeakingTest.java
gcc -O2 -w -DPEAK_H_D600="\"$D6/apps/peaking/peak.h\"" -o $B/d600ref host/d600ref.c
echo "== loader, screen off";   java -cp "$B:$CP" LoaderTest "$FW" $L
echo "== loader, in Live View"; java -cp "$B:$CP" LoaderTest "$FW" $L LV
p() { # name noise brightness base B images settings black
  echo "== focus peaking: $1"; python3 gen_scene.py $B/$1.raw $2 $3 $8; $B/d600ref $B/$1.raw $4 $5 $B/$1.ref
  java -cp "$B:$CP" PeakingTest "$FW" $APP $B 59000 $B/$1.raw $6 $B/$1.ref "$7"; }
p normal 1 1 12 99 220 ""
p noisy 6 0.6 12 99 220 "0"
p dark 3 0.25 4 99 220 "3"
p fixed 3 0.6 14 15 180 "14 B15"
p grainy 7 0.5 12 99 260 "0"
p grainy2 11 0.5 12 99 260 "0"
p off 9 0.6 9 0 180 "1 B0"
p strong 9 0.6 12 20 180 "0 B20"
p night 7 0.6 12 99 260 "0" 360
p night2 5 0.5 9 99 260 "1" 440
