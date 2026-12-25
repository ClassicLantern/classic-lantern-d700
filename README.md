# Classic Lantern D700

**To install it on your camera, [download this zip](https://github.com/ClassicLantern/classic-lantern-d700/releases/latest/download/classic-lantern-d700.zip) and follow the steps below.** You do not need to know how to
program or how to use GitHub. You need a Nikon D700, a memory card and a computer.

> **Before you start:** this changes the software of your camera. It has been tested on **one** camera. If something goes wrong,
> the buttons could stop responding or the camera could stop starting up, and then only a service repair would help. Read the [risks](#risks-read-this-first). You do it at your own risk.

## How to install it, step by step

The zip has everything except the firmware (the software of the camera), which belongs to Nikon and cannot be shared here. You download it from
Nikon, for free, and a small program changes it on your computer. The same steps are in the zip, in `START-HERE.txt`.

### A. Prepare the firmware (on the computer, only once)

1. Unzip the file you downloaded.
2. Check the firmware of your D700: MENU, SETUP MENU (the wrench), Firmware version. It has to say A 1.04 and B 1.03. If it is older, install the official update first.
3. Download the official firmware from Nikon: <https://downloadcenter.nikonimglib.com/en/download/fw/15.html> On Windows, run the file you downloaded; on a Mac, open it. You get a folder called D700Update with `D700_0104.bin` inside. Do not rename it.
4. Copy `D700_0104.bin` into the `patcher` folder of this zip.
5. Install Python 3 from <https://www.python.org/downloads/> if you do not have it.
6. Open a command window in the `patcher` folder. Windows: open the folder, click the address bar at the top, type cmd and press Enter. Mac: right-click the folder and choose New Terminal at Folder.
7. Type this and press Enter.

   ```
   Windows:       py cl_patch.py D700_0104.bin
   Mac or Linux:  python3 cl_patch.py D700_0104.bin
   ```

   It has to say OK. It makes a new file, `patched/B700_0103.BIN`, inside the `patcher` folder. It also makes `original/B700_0103.BIN`: keep it, it is the way back. If it says ERROR, stop: your file is not the right one.

### B. Put it in the camera (only once)

1. Charge the battery fully.
2. Copy `patched/B700_0103.BIN` to the card, outside any folder. Do not rename it. Take the one in `patched`, not the one in `original`: they have the same name.
3. In the camera: MENU, then SETUP MENU (the wrench), then Firmware version. Accept the update.
4. Do not touch the camera until it says that it has finished.
5. Turn the camera off and delete `B700_0103.BIN` from the card.
6. Turn it on and check that all the buttons work as always. The version number does not change.

### C. Prepare the card

1. Open the `card` folder of this zip.
2. Copy everything inside it to the card, outside any folder: D700MOD, APPS and LOGS. Copy what is inside, not the `card` folder itself.
3. If you format the card, these files are deleted: copy them again.

### D. Use it

1. Turn the camera on.
2. With the screen off or in Live View, hold **only** the **OK** button for about 3 seconds, then release it.
3. Open Live View in **Tripod** mode. A small white square shows for a second: it is working. The edges that are in focus are marked in red: turn the focus ring until the red is on what you want sharp.

The apps stay on until you turn the camera off **or it goes to sleep**. After that, hold OK again (see [below](#the-camera-goes-to-sleep-hold-ok-again)).

Something is not clear or does not work? [Open an issue](https://github.com/ClassicLantern/classic-lantern-d700/issues) and tell us.

## The camera goes to sleep: hold OK again

When you do not use the D700 for a while, it goes to sleep to save battery. **When it sleeps it forgets everything in its memory, and the
apps with it.** Nothing is broken: hold **OK** for about 3 seconds again and they are back. You do not have to flash or copy anything.

This is how the D700 works, not a fault of an app, and we have not found a way around it. If focus peaking disappears, this is the
most likely reason.

## What Classic Lantern is

A firmware modification for the **Nikon D700 (firmware A 1.04 / B 1.03)** that lets the camera run apps
from the memory card, in the spirit of Magic Lantern. You flash it once; after that, new apps and
new versions of apps are just files you copy to the card. No more flashing.

> **Classic Lantern is an independent project.** It is inspired by
> [Magic Lantern](https://www.magiclantern.fm/) (Canon), WonderLantern (Nikon Z) and the
> [NikonHacker](https://nikonhacker.com/) community, but it is not affiliated with any of them,
> and it is not affiliated with, endorsed or supported by Nikon.

## How it works, in simple words

- **What it is:** a small change to the camera that lets it run extra programs, called *apps*, from the memory card. The main one is
  **focus peaking**: in Live View it marks what is in focus, which makes manual lenses much easier to use.
- **How it works:** when you hold the button, the camera reads the card and starts the apps. If you do not, it works as always. Focus peaking
  does not touch your photos: the marks are only on the screen.
- **Settings:** `APPS/PEAKING/PEAKING.TXT` holds one number: `0` for fewest marks, up to `3` for most. You can change it on a computer with any text editor.
- **More apps:** on the computer, copy its folder into `APPS` and write its name in `APPS/APPS.TXT`. To turn it off, put a `#` in front of its name. You do not have to change the camera again.
- **How apps are made:** only if you want to make your own. An app is a small program written in C. You write it on a computer, turn it into a file
  the camera understands, copy it to the card and hold the button to try it. Start from the [hello](apps/hello/hello.c) example, which only
  writes a text file, and follow [docs/APPS.md](docs/APPS.md).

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

## How it works, in more detail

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
- **Focus peaking:** the marks show in Live View. In low light the owner finds version 1.1 much better than 1.0, which marked the grain as if it
  were in focus. Measured with an earlier build: about 14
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

## Installing it, in more detail

The same steps as [above](#how-to-install-it-step-by-step), with the technical details.

### What you need

- A Nikon D700 with firmware **A 1.04 and B 1.03**: MENU → SETUP MENU (wrench) → Firmware version. If yours is
  older, install the official update first.
- The official firmware file `D700_0104.bin` from
  [Nikon's download center](https://downloadcenter.nikonimglib.com/en/download/fw/15.html). Do not edit it.
- Python 3 on your computer (no extra packages).
- The [zip of the latest release](https://github.com/ClassicLantern/classic-lantern-d700/releases/latest/download/classic-lantern-d700.zip), which has the `patcher` and
  `card` folders.

### 1. Patch the firmware (on your computer)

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

### 2. Flash it (on the camera, once)

1. Charge the battery fully.
2. Copy `patched/B700_0103.BIN` to the **root** of the card. Do not rename it.
3. MENU → SETUP MENU → Firmware version, and start the update.
4. Wait until the screen says the update is complete. Do not touch anything or open the card door.
5. Turn the camera off.
6. Delete `B700_0103.BIN` from the card.

The firmware version still reads B 1.03. Before loading anything, check that all the buttons work.

### 3. Install the apps (on the card)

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

### 4. Run it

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
