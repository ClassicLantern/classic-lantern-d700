# Classic Lantern D700: technical notes

How the firmware modification, its loader and focus peaking work. For writing apps see [APPS.md](APPS.md).

`D700_0104.bin` is not encrypted. It holds firmware A 1.04 (H8S processor, bytes 0–0x80001) and firmware B 1.03 (Fujitsu FR,
big endian, 0x700000 bytes from 0x80002). Each ends with its CRC-16 (0x1021). B is at CPU address `0x40000`. Its kernel is
µITRON; system calls are `INT #0x40` with the code in R12. Names of functions are ours.

**How sure we are.** "Camera" = seen on a real D700. Everything else comes from reading or emulating the firmware.

## Firmware patch

| Address | Change |
|---|---|
| `0x2B1AF0` | "Save/load settings" menu, function *open*: `0x240770` → `loader_open` (`0x5D0000`) |
| `0x136644` | address of the function that the button task calls to get the button map: `0x1377AE` → `keys_hook` (`0x5D0180`) |
| `0x5D0000`–`0x5D0323` | the loader (804 bytes), in an area that is all `FF` |
| end of block B | CRC-16 |

The official updater accepts `D700????.BIN` (A and B) and `B700????.BIN` (only B). It checks the signature text and the CRC, not
the version. Updating with only B works (camera).

## Loader (`loader/loader.c`)

- Both functions call the original first, always, and return its result.
- `keys_hook` runs each time the button task (0x11) reads the buttons. OK is bit `0x04000000` of the map (camera).
- It loads when OK has been the only button for 2–60 seconds and is released, and either the screen is off
  (`0x9F0282AC` & C0 = 0) or Live View is running (`0x9F0253D8`, the same test the firmware makes at `0x12F218`).
- Its state is 24 bytes at `0x6800B988`, on-chip RAM that the firmware does not use. After power-up they hold noise, so they only count with
  their signature, and only while the millisecond clock (`0x68000114`) has not gone back.
- Loading: `A:\D700MOD\D700APP.BIN` to `0x9EE0B0A0`; checks size, header and sum; flushes the caches; calls the app.

## Launcher (`apps/launcher`)

- It is an ordinary package for the loader, which puts it at `0x9EE0B0A0`. Its first instructions copy it to `0x9EE790A0`, the last 10 KB of the
  same buffer, and go on there. So each app finds the same address and the same conditions as if the loader had run it.
- It reads `APPS\APPS.TXT` and runs each app in turn. Before each one it saves its log, so if an app stops the camera the log says which.
- It only uses card functions that had already worked on the camera. That is why there is a list, as on the D3300, instead of looking for folders,
  as on the D600.

## Sleep

When the camera goes to sleep the main processor loses all its memory, on-chip and external, and starts from zero when it wakes
(camera). So nothing in RAM can last, and the app has to be loaded again.

## Memory

- External RAM: no 64 KB block was left untouched after Live View and photos (camera). So we know no external memory for apps that stay active.
- `0x6800B988`–`0x6800FFFF` of on-chip RAM is free: it kept its contents after a burst and Live View (camera). HDMI, USB and video output were not covered.
- Code runs fastest from on-chip RAM. External RAM is only fast when read in sequence (camera).

## Display and Live View

- Image layer: 640×480, planar YCbCr 4:2:0, source `0x9EE7B8A0`. Menus and Live View are drawn there (camera). In Live View the picture takes
  640×426.
- To show it, the firmware sets bit 3 of `0x9F0282AD` and calls `set_flg(0x11, 8)`. In Live View that call is at `0x130D18`,
  after the picture has been scaled.

## Focus peaking app (`apps/peaking`)

- **Where it lives:** the resident part (3.7 KB of code and its data) from `0x6800B9A0`, and a copy of the interrupt table at `0x6800FC00`.
- **Hook:** the processor's table register (TBR) points to the copy, with one entry changed: 0x40, the system calls. Only when the
  return address is `0x130D1A` (the Live View call above) does it paint, in the Live View task and before the image is shown.
  Every other call goes on to the original handler.
- **Checks before installing:** the instructions at the hook points are the ones expected, the copies are correct, and an
  interrupt works with the new table. If not, it installs nothing.
- **Algorithm:** the one of the D600 ([peak.h](https://github.com/ClassicLantern/classic-lantern-d600/blob/main/apps/peaking/peak.h)).
  An edge is marked if its step is above the threshold, is the largest of the 7 around it, and is at least 60 % of their
  range. Threshold T = base + 2·max(global median, strength·zone noise), with base 12/9/6/4 for levels 0/1/2/3.
- **Low light, only on the D700:** black pixels show no noise, so in the zone 0 (brightness 0-31) the threshold of the D600 falls to the minimum and
  the noise of its brighter pixels gets marked. In a real image in low light, a little darker, 471 of 555 marks were there. Now noise is
  recognised by the lowest noise among the zones 1-4, because detail raises one zone or another and noise raises all of them. If there is noise, the threshold rises
  inside zone 0 up to that of zone 1, zones with few samples use the ones next to them, and only marks with 2 more (3 with a lot of noise)
  in the 7×7 cells around are painted. Without noise the marks are those of the D600.
- **Limit:** four pixels are tested at once, and a jump of 240 or more (of 255) between two neighbouring pixels could go unseen.
- **Speed:** each row is copied in sequence to on-chip RAM and analysed there. Most of the work is in assembly.

## Not explained

In one test with an early build, MENU had to be pressed twice to open the menu. It did not happen again, and the log shows that no
Classic Lantern code was in memory at that moment.
