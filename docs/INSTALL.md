# Installing Classic Lantern D700

> **Before you start:** this changes the software of your camera. It has been tested on **one** camera. If something goes wrong,
> the buttons could stop responding or the camera could stop starting up, and then only a service repair would help. You do it at your own risk. Read [all the risks](#risks).

You do not need to know how to program. Take your time and do not skip steps.

## Step by step

The zip has everything except the firmware (the software of the camera), which belongs to Nikon and cannot be shared here. You download it from
Nikon, for free, and a small program changes it on your computer. The same steps are in the zip, in `START-HERE.txt`.

### A. Prepare the firmware (on the computer, only once)

1. [Download the zip](https://github.com/ClassicLantern/classic-lantern-d700/releases/latest/download/classic-lantern-d700.zip) and unzip it.
2. Check the firmware of your D700: MENU, SETUP MENU (the wrench), Firmware version. It has to say A 1.04 and B 1.03. If it is older, install the official update first.
3. Download the official firmware from Nikon: <https://downloadcenter.nikonimglib.com/en/download/fw/15.html> On Windows, run the file you downloaded; on a Mac, open it. You get a folder called D700Update with `D700_0104.bin` inside. Do not rename it.
4. Copy `D700_0104.bin` into the `patcher` folder of the zip.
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

1. Open the `card` folder of the zip.
2. Copy everything inside it to the card, outside any folder: D700MOD, APPS and LOGS. Copy what is inside, not the `card` folder itself.
3. If you format the card, these files are deleted: copy them again.

### D. Use it

1. Turn the camera on.
2. With the screen off or in Live View, hold **only** the **OK** button for about 3 seconds, then release it.
3. Open Live View in **Tripod** mode. A small white square shows for a second: it is working. The edges that are in focus are marked in red: turn the focus ring until the red is on what you want sharp.

The apps stay on until you turn the camera off **or it goes to sleep**. After that, hold OK again (see [here](../README.md#the-camera-goes-to-sleep-hold-ok-again)).

Something is not clear or does not work? [Open an issue](https://github.com/ClassicLantern/classic-lantern-d700/issues) and tell us.

## Going back to the official firmware

Flash `original/B700_0103.BIN` with the same steps as in part B. It is the same way in as the patched file.
From reading the updater, Nikon's own `D700_0104.bin` should also be accepted. Neither has been tried on the camera.

## Risks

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

## What has been tested

What has been checked on a real Nikon D700, and what has not. Unedited log files written by the camera are in
[docs/camera-tests](camera-tests).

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

## Technical details

You do not need this part to install it.

### The patcher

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

### Files on the card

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

### How apps are loaded

- The camera powers on as usual. Nothing is loaded and the card is not read.
- Hold **only** the **OK** button for about 3 seconds and release it, with the screen off or in Live View:
  Classic Lantern loads the apps listed in `APPS/APPS.TXT` on the card and runs them.
- Apps stay active until you turn the camera off **or it goes to sleep** (when the exposure meter turns
  off). On the D700 sleep clears the memory, so hold OK again afterwards.
- This repository contains no Nikon firmware, original or modified. The patcher applies the
  changes on your own computer to the official file you download from Nikon.

- Holding another button at the same time cancels the long press. More than a minute does not count either.
- In the menus, in playback and in the information screen a long press of OK does nothing new.
- Once the apps are loaded, later long presses do nothing, so you cannot switch them off by accident.
- After the camera sleeps, hold OK again.
- **Second way to load them:** MENU → SETUP MENU → Save/load settings. The menu keeps its normal use.

### Memory

The D700 has very little free memory for apps that stay active, about 18 KB, and focus peaking takes nearly all of it. Apps
that do something and finish work next to it, but a second app that stays active does not fit for now. The launcher refuses it and says so
in its log.

### Differences between the cameras

| | D600 | D3300 | D700 |
|---|---|---|---|
| Button | zoom-out (ISO), on release | i, after 3 seconds | OK, on release |
| Where | anywhere | Live View and information screen | Live View and screen off |
| Later long presses | passed to the apps | ignored | ignored |
| Finding apps | every folder in `APPS` | the folders listed in `APPS/APPS.TXT` | the folders listed in `APPS/APPS.TXT` |
| Several apps active at once | yes | yes | not next to focus peaking (memory) |
| Apps stay until | power-off | power-off | power-off or sleep |
| Peaking color | red | 7 colors | red |

[Back to the main page](../README.md)
