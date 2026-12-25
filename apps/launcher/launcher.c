/* Classic Lantern D700 app: launcher.
   Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later.

   Installed as D700MOD\D700APP.BIN, the file the Classic Lantern loader runs. It runs the apps in the folder APPS at the root
   of the card, with the same layout as Classic Lantern D3300 and D600:

     APPS\PEAKING\PEAKING.BIN     each app in its own folder; the program has the folder's name
     APPS\PEAKING\PEAKING.TXT     plus any files of its own
     APPS\APPS.TXT                the folders to load, one per line, in that order (# = comment)

   Without APPS.TXT it loads only PEAKING. Each app is loaded at the same place as the loader would, one after another; one that has
   to stay active leaves a part of itself in memory of its own, and the launcher refuses two apps that want the same memory.
   Writes LOGS\LAUNCHER.TXT. */
#include "../../sdk/d700.h"
#define MAX_APPS 8
#define MAX_SIZE (CL_LAUNCHER - CL_APP_BASE)
static char list[1024], text[1200], *lp;
static char dir[24], path[40];
static struct { char name[9]; u32 start, end; } app[MAX_APPS];
static u32 napps;

static void ps(const char *s){ while (*s && lp < text + sizeof text - 2) *lp++ = *s++; }
static void nl(void){ ps("\r\n"); }
static void save_log(void){
    u32 done; int fd;
    if (!CARD_ready()) return;
    CARD_begin(CARD_BUSY);
    fd = CF_create("A:\\LOGS\\LAUNCHER.TXT", 0);
    if (fd >= 0) { CF_write(fd, text, (u32)(lp - text), &done); CF_close(fd); }
    CF_sync();
    CARD_end(~CARD_BUSY);
}
static char *join(char *d, const char *s){ while (*s) *d++ = *s++; *d = 0; return d; }
static int same(const char *a, const char *b){ while (*a && *a == *b) { a++; b++; } return *a == *b; }
/* Folder name: 1-8 characters A-Z 0-9 _ - (8.3 names). Converts to upper case. */
static int folder_ok(char *n){
    int len = 0;
    for (; n[len]; len++) {
        char c = n[len];
        if (c >= 'a' && c <= 'z') n[len] = c = (char)(c - 32);
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) return 0;
    }
    return len >= 1 && len <= 8;
}
/* Reads a whole file; returns its size, 0 if it is not there, -1 if it is too big or cannot be read. */
static int read_file(const char *name, void *to, u32 max){
    u32 st[8], got = 0, sz; int fd, r = 0;
    if (!CARD_ready()) return -1;
    CARD_begin(CARD_BUSY);
    if (CF_stat(name, st) == 0) {
        sz = st[5]; r = -1;
        if (sz <= max && (fd = CF_open(name, 0, 0)) >= 0) { if (CF_read(fd, to, sz, &got) == 0 && got == sz) r = (int)sz; CF_close(fd); }
    }
    CARD_end(~CARD_BUSY);
    return r;
}
/* Loads and runs one app. Returns the text for the log. */
static const char *run_app(const char *name, u32 from){
    u32 *p = (u32 *)CL_APP_BASE, sum = 0, a, e; int n, r;
    for (u32 i = 0; i < napps; i++) if (same(app[i].name, name)) return "listed twice, ignored";
    if (napps >= MAX_APPS) return "ignored, already 8 apps";
    join(join(join(join(path, dir), "\\"), name), ".BIN");
    n = read_file(path, p, MAX_SIZE);
    if (!n) return "no NAME.BIN with the folder's name";
    if (n < 0) return "too big or cannot be read";
    if (n < 40 || (n & 3) || p[0] != CL_APP_MAGIC || p[1] + 16 != (u32)n || p[3] != 0 || p[6] != CL_RES_MAGIC) return "not a Classic Lantern app for the D700";
    for (u32 i = 0; i < p[1] >> 2; i++) sum += p[4 + i];
    if (sum != p[2]) return "corrupt (checksum)";
    a = p[7]; e = p[8];
    if (a != e && (a > e || a < CL_RES_BASE || e > CL_RES_END)) return "address not allowed";
    for (u32 i = 0; i < napps; i++) if (a < app[i].end && e > app[i].start) return "its memory overlaps another app";
    save_log();                                /* if this app stops the camera, the log says which one it was */
    flush_caches();
    r = ((int (*)(u32, const char *))(CL_APP_BASE + 16))(from | CL_FROM_LAUNCHER, dir);
    if (r < 0) return "did not start";
    join(app[napps].name, name); app[napps].start = a; app[napps].end = e; napps++;
    return a != e ? "loaded" : "done";
}
int app_main(u32 from){
    int n; char *p, *q, *next, *e;
    lp = text; napps = 0;
    ps("Classic Lantern D700 launcher 1.0, started from "); ps(from == CL_FROM_BUTTON ? "the OK button" : "the Save/load settings menu"); nl();
    n = read_file("A:\\APPS\\APPS.TXT", list, sizeof list - 1);
    if (n <= 0) { ps(n ? "APPS\\APPS.TXT cannot be read" : "no APPS\\APPS.TXT"); ps(": loading PEAKING"); nl(); n = (int)(join(list, "PEAKING") - list); }
    list[n] = 0;
    for (p = list; *p; p = next) {
        for (q = p; *q && *q != '\r' && *q != '\n'; q++) ;
        next = *q ? q + 1 : q; e = q;
        while (p < e && (*p == ' ' || *p == '\t')) p++;
        while (e > p && (e[-1] == ' ' || e[-1] == '\t')) e--;
        *e = 0;
        if (!*p || *p == '#') continue;
        if (folder_ok(p)) { ps("APPS\\"); ps(p); ps(": "); join(join(dir, "A:\\APPS\\"), p); ps(run_app(p, from)); }
        else { if (e - p > 40) p[40] = 0; ps(p); ps(": invalid folder name (1-8 letters, digits, _ -)"); }
        nl();
    }
    ps("end"); nl();
    save_log();
    return 0;
}
