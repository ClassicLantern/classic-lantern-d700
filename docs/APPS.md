# Writing apps for Classic Lantern D700

An app is a small program, written in C (or FR assembly), that the launcher reads
from the card and runs inside the camera. Start from the example in [apps/hello/hello.c](../apps/hello/hello.c).

Everything here is for the Nikon D700 with firmware **B 1.03** only. Firmware addresses are
different in any other version.

## Build

You need the `fr30-elf` toolchain **with the fix described in [toolchain](../toolchain/README.md)**, and Python 3.

```
python3 sdk/mkapp.py HELLO.BIN apps/hello/hello.c
```

Put it on the card as `APPS/HELLO/HELLO.BIN` (folder and program with the same name, 1–8 letters, digits, `_` or `-`) and add a line
`HELLO` to `APPS/APPS.TXT`. `./build_all.sh` rebuilds everything and refreshes the
`card` folder.

## When and where an app runs

The loader in the firmware runs `D700MOD/D700APP.BIN`, the launcher. For each app in the list, the launcher reads it, checks it, flushes the
caches and calls

```c
int app_main(u32 from, const char *dir);
```

- `dir` is the folder of the app, for example `A:\APPS\HELLO`. Read it with `CL_DIR(from, dir)`: an app can also be run without
  the launcher, as `D700MOD/D700APP.BIN`, and then there is no second argument.
- Return 1 if the app stays active, 0 if it has finished, or a negative number if it could not start.
- `CL_BUTTON(from)` tells whether it was the OK button or the menu:

| Started from | Task | What to keep in mind |
|---|---|---|
| OK button | button task (0x11, 8 KB stack) | While your code runs, the camera does not process buttons. The screen may be off. |
| Save/load settings | menu task (0x18, 8 KB stack) | The menu is on the screen. |

Return soon. Card access and short sleeps (`cl_dly_tsk`) are fine; endless loops are not. With OK the apps are run once: later
long presses do nothing until the camera sleeps or is turned off. The menu runs them every time, so an app that stays active has to notice that it is
already there, as focus peaking does.

## Memory

- Every app is loaded at the same address, `0x9EE0B0A0`, one after another. It has up to `0x9EE790A0` (450,560 bytes) for code and
  data; the launcher is right after it, so do not write there. This is the camera's own buffer for "Load settings": **it is only yours until
  `app_main` returns.**
- To stay active an app must copy a part of itself to memory that the firmware does not use. The only such memory we know is
  `0x6800B9A0`–`0x6800FFFF`, about 18 KB of on-chip RAM. Say which part you use when you build the app, and the launcher will
  refuse two apps that want the same memory:

  ```
  python3 sdk/mkapp.py MYAPP.BIN myapp.c --resident 6800B9A0-6800C9A0
  ```

- **Focus peaking uses nearly all of it**, so for now an app that stays active cannot be loaded together with it.
- `0x6800B988`–`0x6800B99F` holds the state of the loader. Do not touch it.
- All memory is lost when the camera sleeps.

## SDK (sdk/)

| File | What it is |
|---|---|
| `d700.h` | Firmware functions and addresses: card files (`CF_*`), screen, millisecond clock, what the launcher gives to an app. |
| `lib.s` | `cl_dly_tsk`, `img_refresh`, `flush_caches`. |
| `app_crt.s`, `app.ld` | Entry code and linker script. |
| `mkapp.py` | Builds the package. |
| `check_flags.py` | Looks for two compiler bugs in the result. All the builds run it. |

Card paths need a drive letter and 8.3 names: `A:\LOGS\HELLO.TXT`. Wrap card access as the examples do:
`CARD_ready()`, `CARD_begin()`, …, `CARD_end()`. Write logs to `A:\LOGS`.

## Package format ("D7AP")

16-byte header, big endian: magic `0x44374150`, code length (multiple of 4), sum of its 32-bit words, 0. Then the code, which
starts with its entry point (8 bytes) and three words: the mark `0x52455331` ("RES1") and the start and end of the memory where the app stays, or 0 and 0.

Test on the [emulator](../tests/README.md) first, then on a camera.
