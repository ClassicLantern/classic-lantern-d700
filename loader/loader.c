/* Classic Lantern loader v1 for the Nikon D700 (firmware B 1.03). Two entries:
   - loader_open: opening the Save/load settings menu, which keeps working.
   - keys_hook: takes the place of the call to 0x1377AE in the button task (one address changed, at 0x136644).
   Both read A:\D700MOD\D700APP.BIN. Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later. */
#include "../sdk/d700.h"
#define OK_KEY  0x04000000u                    /* seen on the camera */
#define HOLD_MIN 2000u
#define HOLD_MAX 60000u
#define DISPLAY (*(volatile u8 *)0x9F0282AC)   /* seen: C7 = screen on (menus), 04 = off */
/* Live View running: the same test the firmware makes before it draws each image (0x12F218). Seen: 03078000 in Live View,
   C3008000 in the menu afterwards, 0 before the first Live View. */
#define LIVE ((*(volatile u8 *)0x9F0253D8 & 0x80) == 0 && (*(volatile u8 *)0x9F0253D8 & 0x22))
/* State: 24 bytes of on-chip RAM that the firmware never touches. They hold noise after power-up and after sleep, so they
   only count with their signature, and only while the clock has not gone back (a restart sets it to 0). */
typedef struct { u32 sig, nsig, last, since, done, spare; } ok_state;
#define ST ((volatile ok_state *)0x6800B988u)
#define SIG 0x434C4F4Bu
static u32 load(const char *name){             /* same checks, functions and buffer as loader v0 and the camera's own menu */
    u32 st[8], *p = (u32 *)CL_APP_BASE, got = 0, sz, ok = 0;
    if (*(volatile u8 *)0x9F025E28 & 0x40) return 0;
    if (*(volatile u8 *)0x9F03AE07 == 2) return 0;
    if (!CARD_ready()) return 0;
    CARD_begin(CARD_BUSY);
    if (CF_stat(name, st) == 0) {
        sz = st[5];
        if (sz >= 20 && sz <= CL_APP_MAX && !(sz & 3)) {
            int fd = CF_open(name, 0, 0);
            if (fd >= 0) { ok = CF_read(fd, p, sz, &got) == 0 && got == sz; CF_close(fd); }
        }
    }
    CARD_end(~CARD_BUSY);
    if (!ok) return 0;
    if (p[0] != CL_APP_MAGIC || p[1] + 16 != sz || p[3] != 0) return 0;
    u32 sum = 0, n = p[1] >> 2;
    for (u32 i = 0; i < n; i++) sum += p[4 + i];
    return sum == p[2];
}
static void run_app(u32 from){ flush_caches(); ((void (*)(u32))(CL_APP_BASE + 16))(from); }
/* Called each time the camera reads the buttons, in its button task. map = buttons held now. */
static void ok_button(u32 map, const char *name, void (*before)(void)){
    u32 now = CL_CLOCK_MS, held;
    if (ST->sig != SIG || ST->nsig != ~SIG || now < ST->last) { ST->since = 0; ST->done = 0; ST->sig = SIG; ST->nsig = ~SIG; }
    ST->last = now;
    if (ST->done) return;                      /* loaded: nothing else until the camera sleeps or is switched off */
    if (map == OK_KEY) { if (!ST->since) ST->since = now ? now : 1; return; }
    held = ST->since ? now - ST->since : 0; ST->since = 0;
    if (map || held < HOLD_MIN || held > HOLD_MAX) return;       /* another button too, or not long enough */
    if ((DISPLAY & 0xC0) && !LIVE) return;     /* in Live View or with the screen off: in menus and playback OK means something else */
    if (!load(name)) return;
    ST->done = 1;
    if (before) before();
    run_app(1);
}
#define ORIG_open ((u32(*)(void))0x00240770)
#define ORIG_keys ((u32(*)(void))0x001377AE)
static const char app[] = "A:\\D700MOD\\D700APP.BIN";
u32 loader_open(void){ u32 r = ORIG_open(); if (load(app)) run_app(0); return r; }
u32 keys_hook(void){ u32 map = ORIG_keys(); ok_button(map, app, 0); return map; }
