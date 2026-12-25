# Writing apps for Classic Lantern D700

An app is a small program, written in C (or FR assembly), that the Classic Lantern loader reads
from the card and runs inside the camera. Start from the example in [apps/hello/hello.c](../apps/hello/hello.c).

Everything here is for the Nikon D700 with firmware **B 1.03** only. Firmware addresses are
different in any other version.

## Build

You need the `fr30-elf` toolchain **with the fix described in [toolchain](../toolchain/README.md)**, and Python 3.

```
python3 sdk/mkapp.py D700APP.BIN apps/hello/hello.c
```

Copy the result to the card as `D700MOD/D700APP.BIN`. `./build_all.sh` rebuilds everything and refreshes the
`card` folder.

## When and where an app runs

The loader reads the app, checks it, flushes the caches and calls

```c
void app_main(u32 from);     /* from: 1 = OK button, 0 = Save/load settings menu */
```

| `from` | Task | What to keep in mind |
|---|---|---|
| 1 | button task (0x11, 8 KB stack) | While your code runs, the camera does not process buttons. The screen may be off. |
| 0 | menu task (0x18, 8 KB stack) | The menu is on the screen. |

Return soon. Card access and short sleeps (`cl_dly_tsk`) are fine; endless loops are not. With OK the app is run once: later
long presses do nothing until the camera sleeps or is turned off. The menu runs it every time.

## Memory

- The app is loaded at the fixed address `0x9EE0B0A0`, up to 460,800 bytes. This is the camera's own buffer for
  "Load settings": **it is only yours until `app_main` returns.**
- To stay active an app must copy a part of itself to memory that the firmware does not use. The only such memory we know is
  `0x6800B9A0`–`0x6800FFFF`, about 18 KB of on-chip RAM. Focus peaking uses it.
- `0x6800B988`–`0x6800B99F` holds the state of the loader. Do not touch it.
- All memory is lost when the camera sleeps.

## SDK (sdk/)

| File | What it is |
|---|---|
| `d700.h` | Firmware functions and addresses: card files (`CF_*`), screen, millisecond clock. |
| `lib.s` | `cl_dly_tsk`, `img_refresh`, `flush_caches`. |
| `app_crt.s`, `app.ld` | Entry code and linker script. |
| `mkapp.py` | Builds the package. |
| `check_flags.py` | Looks for two compiler bugs in the result. All the builds run it. |

Card paths need a drive letter and 8.3 names: `A:\LOGS\HELLO.TXT`. Wrap card access as the examples do:
`CARD_ready()`, `CARD_begin()`, …, `CARD_end()`. Write logs to `A:\LOGS`.

## Package format ("D7AP")

16-byte header, big endian: magic `0x44374150`, code length (multiple of 4), sum of its 32-bit words, 0. Then the code, which
starts with its entry point.

Test on the [emulator](../tests/README.md) first, then on a camera.
