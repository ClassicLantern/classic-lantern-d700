# Camera test logs

Unedited log files written by a real Nikon D700 (firmware B 1.03) to its card. Only the file names were changed. They come
from **development builds**: the final build writes no logs unless you ask for them, so there is no log of it. Numbers are
hexadecimal.

| File | What it shows |
|---|---|
| `development/1-BUTTONS.TXT` | Button map and milliseconds. `04000000` is OK, held for 9.7 seconds with the screen off (`disp` 04). |
| `development/2-BEFORE-SLEEP.TXT` | Marks left in memory are still there while the camera is awake (`3E` of `3E`). |
| `development/3-AFTER-SLEEP.TXT` | After one minute asleep: clock restarted, 0 marks left. Sleep clears the memory. |
| `development/4-PEAKING-TIMES.TXT` | Focus peaking, build 4: 500 images. `analysis ms` / `analysis rows` = 0.215 ms per row. |
| `development/5-REHEARSAL.TXT`, `6-REHEARSAL-PEAKING.TXT` | The OK button code tried from RAM, before writing it to flash: OK loaded focus peaking (build 7, the one in this repository). `result` 0 = no error. |
