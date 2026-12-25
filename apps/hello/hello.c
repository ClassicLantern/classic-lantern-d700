/* Classic Lantern D700 example app: "hello". Writes LOGS\HELLO.TXT and finishes: nothing stays in memory.
   Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later. */
#include "../../sdk/d700.h"
static char text[256];
static char *put(char *p, const char *s){ while (*s) *p++ = *s++; return p; }
/* no division: this processor needs a library function for it */
static char *dec(char *p, u32 v){
    static const u32 ten[] = { 1000000000, 100000000, 10000000, 1000000, 100000, 10000, 1000, 100, 10, 1 };
    int on = 0;
    for (int i = 0; i < 10; i++) { char c = '0'; while (v >= ten[i]) { v -= ten[i]; c++; } if (c != '0' || on || i == 9) { *p++ = c; on = 1; } }
    return p;
}
int app_main(u32 from, const char *dir){
    char *p = text; u32 done = 0; int fd, ok = 0;
    p = put(p, "Hello from Classic Lantern on the Nikon D700!\r\nfolder: "); p = put(p, CL_DIR(from, dir));
    p = put(p, "\r\nstarted from: "); p = put(p, CL_BUTTON(from) ? "the OK button" : "the menu");
    p = put(p, "\r\nmilliseconds since the camera woke up: "); p = dec(p, CL_CLOCK_MS); p = put(p, "\r\n");
    if (!CARD_ready()) return -1;
    CARD_begin(CARD_BUSY);
    fd = CF_create("A:\\LOGS\\HELLO.TXT", 0);
    if (fd >= 0) { ok = CF_write(fd, text, (u32)(p - text), &done) == 0 && done == (u32)(p - text); CF_close(fd); }
    CF_sync();
    CARD_end(~CARD_BUSY);
    return ok ? 0 : -1;
}
