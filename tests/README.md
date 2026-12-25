# Tests

They run the **real patched firmware** on the NikonHacker FR emulator. Only the card functions and the system calls are simulated. You
need your own `patched/B700_0103.BIN` (see the [patcher](../patcher)); it is not included.

```
./build_all.sh
tests/run.sh patched/B700_0103.BIN "CLASSPATH" /path/to/classic-lantern-d600
```

`CLASSPATH` is the compiled Java emulator of [nikon-firmware-tools](https://github.com/simeonpilgrim/nikon-firmware-tools) and the
libraries it includes. It also needs a JDK, `gcc` and Python 3, and a copy of the D600 repository, for the original focus peaking algorithm.

| File | What it checks |
|---|---|
| `LoaderTest.java` | Short and long presses of the buttons, with the screen off, in the menus and in Live View; damaged or missing app; no card; sleep; the menu. The launcher: several apps, order, disabled, damaged, missing or too big apps, two apps that want the same memory, bad lists. Registers and stack intact on every call. |
| `PeakingTest.java` | Installation, other system calls untouched, Live View images, opening again, sleep, unknown firmware. The marks are compared one by one with those of the D600 algorithm, plus the rules for noise. |
| `host/d600ref.c` | The original D600 algorithm on the PC: the reference. |
| `gen_scene.py` | Makes a synthetic Live View image, half sharp and half out of focus. |

**Passing the tests does not prove that something works on a camera.** The emulator does not count the time memory takes: one build that should
have been 2.3 times faster was only 1.3 times faster on the camera.
