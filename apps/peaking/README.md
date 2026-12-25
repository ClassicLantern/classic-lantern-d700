# Focus peaking (Classic Lantern D700 app)

Marks in red, in Live View, the edges that are in focus. It measures how wide each edge transition is, not
just its contrast, so out-of-focus edges with strong contrast are not marked. In low light the
threshold adapts to the image noise. It is the same algorithm as in Classic Lantern D600, and in the tests it marks exactly
the same points.

## Install

The folder `APPS/PEAKING` with `PEAKING.BIN` and, optionally, `PEAKING.TXT`, and a line `PEAKING` in `APPS/APPS.TXT`. Hold **OK** for about 3 seconds
with the screen off or in Live View. A white square shows during the first second of Live View.

Peaking stays on until the camera is turned off or goes to sleep. Loading it again changes nothing.

## Use the Tripod mode

Use the **Tripod** mode of Live View (Shooting menu → Live view → Live view mode). At f/1.4, in the first tests, more of the scene looked
in focus than it should; after changing to Tripod mode it looked right. We think the other mode does not show the
real aperture, but this has not been compared directly.

## PEAKING.TXT

One line of text. Examples: `0`, `2`, `0 B20`. The file is read when the app is loaded.

| Value | Meaning |
|---|---|
| `0`, `1`, `2`, `3` | Sensitivity level: `0` fewest marks … `3` most marks. Default `0`. |
| `10` … `40` | Threshold base set directly (level 1 = 9, level 0 = 12). Higher = fewer marks. |
| `B0` … `B30` | Fix the strength of the low-light filter. `B0` = off. Without a `B` it is automatic. |
| `L` | Write logs: `LOGS/PKn.TXT` when it is loaded, and measurements each time Save/load settings is opened. |
| `C` | With `L`: also save a Live View image without marks (`LOGS/LVn.BIN`). Only for tests. |

## Performance

On the camera, with an earlier build of the same algorithm: 0.215 ms per row, all marks renewed every 1.8 images, about 14
images per second. The app compares two time budgets (25 and 40 ms per image) and keeps the long one only if it does not slow Live
View down; the camera tested chose 25.

## Build

```
sh apps/peaking/build.sh
```

| File | What it is |
|---|---|
| `resident.c`, `resident.s` | the part that stays in memory and paints each image |
| `peaking.c`, `tbr.s` | the installer, which the launcher runs once |

It stays in `0x6800B9A0`–`0x6800FFFF`, nearly all the free on-chip memory of the camera.

How it works: [docs/TECHNICAL.md](../../docs/TECHNICAL.md).
