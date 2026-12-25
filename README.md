# Classic Lantern D700

A firmware modification for the **Nikon D700 (firmware A 1.04 / B 1.03)** that lets the camera run apps
from the memory card, in the spirit of Magic Lantern. You flash it once; after that, new apps and
new versions of apps are just files you copy to the card. No more flashing.

> **Classic Lantern is an independent project.** It is inspired by
> [Magic Lantern](https://www.magiclantern.fm/) (Canon), WonderLantern (Nikon Z) and the
> [NikonHacker](https://nikonhacker.com/) community, but it is not affiliated with any of them,
> and it is not affiliated with, endorsed or supported by Nikon.

## The Classic Lantern family

Classic Lantern is one project for different Nikon DSLRs, with one goal: letting them run apps from the
memory card, starting with focus peaking for manual lenses. Each camera has its own repository:

| Camera | Firmware | Repository |
|---|---|---|
| Nikon D600 | C 1.04 | [classic-lantern-d600](https://github.com/ClassicLantern/classic-lantern-d600) |
| Nikon D3300 | 1.02 | [classic-lantern-d3300](https://github.com/ClassicLantern/classic-lantern-d3300) |
| Nikon D700 | A 1.04 / B 1.03 | this repository |

They share the card layout, the idea of apps in folders and the focus peaking algorithm. **Their files are not
interchangeable:** each camera has a different processor or firmware. Never flash or load the files of one
camera on another.

## How it works

- The camera powers on as usual. Nothing is loaded and the card is not read.
- Hold **only** the **OK** button for about 3 seconds and release it, with the screen off or in Live View:
  Classic Lantern loads the apps listed in `APPS/APPS.TXT` on the card and runs them.
- Apps stay active until you turn the camera off **or it goes to sleep** (when the exposure meter turns
  off). On the D700 sleep clears the memory, so hold OK again afterwards.
- This repository contains no Nikon firmware, original or modified. The patcher applies the
  changes on your own computer to the official file you download from Nikon.

## Apps

| App | What it does |
|---|---|
| [Launcher](apps/launcher/launcher.c) | Loads the apps in the `APPS` folder. Installed by default. |
| [Focus peaking](apps/peaking/README.md) | Marks in-focus edges in red in Live View, with automatic low-light noise filtering. Installed by default. |
| [Hello](apps/hello/hello.c) | Minimal example for developers: writes a text file. Not on the card. |

Ready-to-copy binaries of the launcher and focus peaking are in the [card](card) folder. Writing your own app: see
[docs/APPS.md](docs/APPS.md).

**Limit:** the D700 has very little free memory for apps that stay active, about 18 KB, and focus peaking takes nearly all of it. Apps
that do something and finish work next to it, but a second app that stays active does not fit for now. The launcher refuses it and says so
in its log.

## Tested on a real camera

What has been checked on a real Nikon D700, and what has not. Unedited log files written by the camera are in
[docs/camera-tests](docs/camera-tests).

- **Firmware patch:** flashed on the camera. It powers on, and holding OK loads focus peaking, in Live View and
  without opening Live View. This is what the owner reports; there is no log of the final build.
- **Launcher:** started with OK, it loaded focus peaking and then ran the `hello` example.
- **Focus peaking:** the marks show in Live View. Measured with an earlier build of the same algorithm: about 14
  images per second, with all marks renewed about every 2 images. In a comparison with a RAW photo taken at f/1.4, the
  marks fell on the sharpest part of the picture.
- **Sleep:** when the camera goes to sleep everything in memory is lost, and OK loads it again.
- **Not checked on the camera:** HDMI or video output (peaking does nothing there), USB, and going back to the official
  firmware.

It has been tested on **one** camera so far. If you try it on yours, please open an issue, whether it works or not.

## Risks: read this first

Classic Lantern changes 804 bytes of the camera firmware, plus its checksum, and runs a few dozen new instructions every
time the camera reads its buttons. It was tested in an emulator with the real patched code and on one D700, but:

- **If something went wrong in the button handling, the buttons could stop responding.** Without buttons you
  cannot reach the firmware update menu to go back, and the camera would need a service repair. This has not
  happened in testing, but it is the main risk.
- **There is no known home recovery if the camera stops starting up**, for example after an interrupted update. Do
  not let the battery run out and do not open the card door during the update.
- Apps run inside the camera's own software. A faulty app can freeze the camera until you turn it off (removing the
  battery if needed); because nothing loads at power-on, the camera then starts normally.
- No warranty of any kind. Nikon does not support this.

## What you need

- A Nikon D700 with firmware **A 1.04 and B 1.03**: MENU → SETUP MENU (wrench) → Firmware version. If yours is
  older, install the official update first.
- The official firmware file `D700_0104.bin` from
  [Nikon's download center](https://downloadcenter.nikonimglib.com/en/download/fw/15.html). Do not edit it.
- Python 3 on your computer (no extra packages).
- From this repository (green **Code** button → **Download ZIP**): the `patcher` folder and the `card` folder.

## 1. Patch the firmware (on your computer)

```
python3 cl_patch.py D700_0104.bin d700_103_loader_v1.json
```

The patcher checks that your file is exactly the official one (size and SHA-256), applies the changes and checks that
the result is exactly the tested build. If a check fails, it writes nothing. It makes two files with the **same
name** in two folders:

| File | What it is | SHA-256 |
|---|---|---|
| `patched/B700_0103.BIN` | firmware B with Classic Lantern | `08728578e7a745f4bc9c67bd169e7ee5a4ae45ab537a9949a69042708aed004a` |
| `original/B700_0103.BIN` | firmware B from Nikon, to go back | `574782b0abac4baed3a45b4e7700e842e2e0e0c7a426c9e40c302d00a73bae76` |

Only firmware B is changed. Firmware A stays as it is.

## 2. Flash it (on the camera, once)

1. Charge the battery fully.
2. Copy `patched/B700_0103.BIN` to the **root** of the card. Do not rename it.
3. MENU → SETUP MENU → Firmware version, and start the update.
4. Wait until the screen says the update is complete. Do not touch anything or open the card door.
5. Turn the camera off.
6. Delete `B700_0103.BIN` from the card.

The firmware version still reads B 1.03. Before loading anything, check that all the buttons work.

## 3. Install the apps (on the card)

Copy the contents of the `card` folder of this repository to the **root** of the card:

```
D700MOD/D700APP.BIN        the launcher (Classic Lantern runs this file; do not move it)
APPS/APPS.TXT              the apps to load: one folder name per line
APPS/PEAKING/PEAKING.BIN   focus peaking: each app in its own folder,
APPS/PEAKING/PEAKING.TXT   with the program named like the folder, plus its own files
LOGS/                      the apps write their logs here
```

- **Add an app:** copy its folder into `APPS` and add its name to `APPS/APPS.TXT`.
  **Disable it:** put a `#` in front of its name.
- Folder names: 1–8 letters, digits, `_` or `-`. Up to 8 apps.
- `LOGS/LAUNCHER.TXT` shows what was loaded.

If you used the first version, without launcher, delete the old `D700MOD` folder first.

Checksums are in `card/SHA256SUMS.txt`. Formatting the card deletes these files: copy them again afterwards.

## 4. Run it

1. Turn the camera on.
2. Hold **only** the **OK** button for about 3 seconds and release it, with the screen off or in Live View.
3. Open Live View. A small white square shows for the first second: focus peaking is active. Use the **Tripod** mode
   of Live View ([why](apps/peaking/README.md#use-the-tripod-mode)).

- Holding another button at the same time cancels the long press. More than a minute does not count either.
- In the menus, in playback and in the information screen a long press of OK does nothing new.
- Once the apps are loaded, later long presses do nothing, so you cannot switch them off by accident.
- After the camera sleeps, hold OK again.
- **Second way to load them:** MENU → SETUP MENU → Save/load settings. The menu keeps its normal use.

## Going back to the official firmware

Flash `original/B700_0103.BIN` with the same steps as in section 2. It is the same way in as the patched file.
From reading the updater, Nikon's own `D700_0104.bin` should also be accepted. Neither has been tried on the camera.

## Differences from the other cameras

| | D600 | D3300 | D700 |
|---|---|---|---|
| Button | zoom-out (ISO), on release | i, after 3 seconds | OK, on release |
| Where | anywhere | Live View and information screen | Live View and screen off |
| Later long presses | passed to the apps | ignored | ignored |
| Finding apps | every folder in `APPS` | the folders listed in `APPS/APPS.TXT` | the folders listed in `APPS/APPS.TXT` |
| Several apps active at once | yes | yes | not next to focus peaking (memory) |
| Apps stay until | power-off | power-off | power-off or sleep |
| Peaking color | red | 7 colors | red |

## For developers

- [docs/APPS.md](docs/APPS.md): how to write and build an app.
- [docs/TECHNICAL.md](docs/TECHNICAL.md): how the firmware modification works.
- [toolchain/README.md](toolchain/README.md): the compiler, and two bugs in it you need to know about.
- [tests/README.md](tests/README.md): emulator and PC tests.

## Credits

- [nikon-firmware-tools](https://github.com/simeonpilgrim/nikon-firmware-tools) (Simeon Pilgrim) and
  [NikonHacker](https://nikonhacker.com/) for the firmware format, the FR disassembler and the emulator.
- Magic Lantern and WonderLantern for showing the way.

## License

GPL-3.0-or-later. See [LICENSE](LICENSE). Nikon, D700 and other names are trademarks of their
respective owners.
