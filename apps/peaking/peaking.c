/* Classic Lantern D700 peaking, installer. The first time it runs it installs the resident part, in RAM only: it is gone
   when the camera is switched off or goes to sleep. Run again, it changes nothing: peaking cannot be switched off by
   accident. GPL-3.0-or-later. Copyright (C) 2026 Classic Lantern contributors. */
#include "resident.h"
#include "build/resident_bin.h"
#define X0 60
#define Y0 60
#define BW 520
#define BH 120
#define SAVE ((u8 *)(CL_APP_BASE + 0x10000))      /* 3 x 93600 bytes */
#define TXT  ((char *)(CL_APP_BASE + 0x60000))
#define SLOT(t, n) (*(volatile u32 *)((t) + VEC_SLOT(n)))
u32 get_tbr(void); void set_tbr(u32); u32 vec_test(u32 table, u32 back);

typedef struct { u8 y, cb, cr; } col;
static const col BLACK = {16,128,128}, WHITE = {235,128,128}, RED = {0x4D,0x55,0xFF};
static const struct { char c; u8 r[7]; } font[] = {
 {'A',{14,17,17,31,17,17,17}},{'E',{31,16,16,30,16,16,31}},{'F',{31,16,16,30,16,16,16}},{'G',{14,17,16,23,17,17,15}},
 {'I',{14,4,4,4,4,4,14}},{'K',{17,18,20,24,20,18,17}},{'N',{17,25,21,19,17,17,17}},{'O',{14,17,17,17,17,17,14}},
 {'P',{30,17,17,30,16,16,16}},{'R',{30,17,17,30,20,18,17}},{'0',{14,17,19,21,25,17,14}},{'1',{4,12,4,4,4,4,14}},
 {'2',{14,17,1,2,4,8,31}},{'3',{31,2,4,2,1,17,14}},{'4',{2,6,10,18,31,2,2}},{'5',{31,16,30,1,1,17,14}},{'6',{6,8,16,30,17,17,14}},
};
static const u32 layer[3] = { IMG_SRC, IMG_BUF0, IMG_BUF1 };
static void fill(u8 *p, int stride, int w, int h, u8 v){ for (; h > 0; h--, p += stride) { volatile u8 *q = p; for (int i = 0; i < w; i++) q[i] = v; } }
static void rect(u8 *b, int x, int y, int w, int h, col c){
    fill(b + y * IMG_W + x, IMG_W, w, h, c.y);
    fill(b + IMG_CB + y / 2 * 320 + x / 2, 320, w / 2, h / 2, c.cb);
    fill(b + IMG_CR + y / 2 * 320 + x / 2, 320, w / 2, h / 2, c.cr);
}
static void text(u8 *b, int x, int y, int s, const char *t){
    for (; *t; t++, x += 6 * s)
        for (u32 k = 0; k < sizeof font / sizeof font[0]; k++) if (font[k].c == *t)
            for (int j = 0; j < 7; j++) for (int i = 0; i < 5; i++)
                if (font[k].r[j] & (16 >> i)) fill(b + (y + j * s) * IMG_W + x + i * s, IMG_W, s, s, WHITE.y);
}
static u8 *plane(u8 *p, int stride, int w, int h, u8 *s, int save){
    for (; h > 0; h--, p += stride) { volatile u8 *q = p; for (int i = 0; i < w; i++, s++) { if (save) *s = q[i]; else q[i] = *s; } }
    return s;
}
static void copy(int save){
    u8 *s = SAVE;
    for (int k = 0; k < 3; k++) { u8 *b = (u8 *)layer[k];
        s = plane(b + Y0 * IMG_W + X0, IMG_W, BW, BH, s, save);
        s = plane(b + IMG_CB + Y0 / 2 * 320 + X0 / 2, 320, BW / 2, BH / 2, s, save);
        s = plane(b + IMG_CR + Y0 / 2 * 320 + X0 / 2, 320, BW / 2, BH / 2, s, save); }
}
static void message(const char *m){
    int n = 0; while (m[n]) n++;
    copy(1);
    for (int k = 0; k < 3; k++) { u8 *b = (u8 *)layer[k];
        rect(b, X0, Y0, BW, BH, RED); rect(b, X0 + 4, Y0 + 4, BW - 8, BH - 8, BLACK);
        text(b, X0 + (BW - n * 36) / 2, Y0 + 40, 6, m); }
    img_refresh();
    for (int i = 0; i < 8; i++) cl_dly_tsk(100);
    copy(0); img_refresh();
}
static char *put(char *p, const char *s){ while (*s) *p++ = *s++; return p; }
static char *hex(char *p, u32 v){ for (int i = 28; i >= 0; i -= 4) *p++ = "0123456789ABCDEF"[(v >> i) & 15]; return p; }
static char *line(char *p, const char *n, u32 v){ p = put(p, n); p = hex(p, v); return put(p, "\r\n"); }
static int save_file(const char *name, const void *b, u32 n){
    u32 done = 0; int e = -1, fd;
    if (!CARD_ready()) return -2;
    CARD_begin(CARD_BUSY);
    fd = CF_create(name, 0);
    if (fd >= 0) { e = CF_write(fd, b, n, &done); CF_close(fd); if (done != n) e = -1; }
    CF_sync();
    CARD_end(~CARD_BUSY);
    return e;
}
static char name[] = "A:\\LOGS\\PK1.TXT", fl[] = "A:\\LOGS\\LV1.BIN", fm[] = "A:\\LOGS\\MAP1.BIN";

static const char *const F[] = { "frames        ", "first ms      ", "last in ms    ", "last out ms   ",
 "gap25 n       ", "gap25 sum     ", "gap25 min     ", "gap25 max     ", "gap40 n       ", "gap40 sum     ", "gap40 min     ", "gap40 max     ", "budget chosen ",
 "idle n        ", "idle sum      ", "idle min      ", "idle max      ",
 "analysis ms   ", "analysis rows ", "analysis max  ", "rounds        ", "full images   ", "paint ms      ", "paint max     ", "marks         ", "marks max     ", "paint cut     ",
 "skip output   ", "skip busy     ", "short budget  ", "captures      ", "capture ms    ", "median        ", "B used        ", "T             ",
 "zone 0        ", "zone 1        ", "zone 2        ", "zone 3        ", "zone 4        ", "zone 5        ", "zone 6        ", "zone 7        ",
 "task sp       ", "lv flags      " };
_Static_assert(sizeof F / sizeof F[0] == sizeof(res_stat) / 4, "log names");

/* only with L in PEAKING.TXT: measurements so far. Peaking stays on. */
static void report(void){
    char *p = TXT; const u32 *s;
    if (RES->st->caps) save_file(fl, (void *)CAP_BUF, IMG_SIZE);      /* first: the message box reuses this buffer */
    save_file(fm, (void *)RES->map, PK_ROWS * PK_WPR * 4);
    p = put(p, "Classic Lantern D700 - peaking 8, report\r\n"); s = (const u32 *)RES->st;
    for (u32 i = 0; i < sizeof F / sizeof F[0]; i++) p = line(p, F[i], s[i]);
    p = line(p, "tbr           ", get_tbr()); p = line(p, "ms clock      ", CL_CLOCK_MS);
    save_file(name, TXT, (u32)(p - TXT));
}
/* PEAKING.TXT in the folder of the app, optional, same format as in the D600: 0-3 = level (0 fewest marks) or 10-40 = threshold base;
   B0-B30 = strength of the brightness threshold (no B = automatic); L = write logs; C = also keep a Live View image */
static void config(res_cfg *g, const char *dir){
    static const u8 lv[4] = { 12, 9, 6, 4 }; char b[64]; u32 got = 0, i, done = 0; int fd;
    g->base = lv[0]; g->kb = 10; g->kauto = 1; g->cap = g->log = 0;
    if (!CARD_ready()) return;
    CARD_begin(CARD_BUSY);
    u32 st[8]; char path[40];
    *put(put(path, dir), "\\PEAKING.TXT") = 0;
    if (CF_stat(path, st) == 0 && (fd = CF_open(path, 0, 0)) >= 0) {
        if (CF_read(fd, b, st[5] < sizeof b ? st[5] : sizeof b, &got) != 0) got = 0;
        CF_close(fd);
    }
    CARD_end(~CARD_BUSY);
    if (got > sizeof b) got = 0;
    for (i = 0; i < got;) {
        if (b[i] == 'C' || b[i] == 'c') g->cap = 1;
        if (b[i] == 'L' || b[i] == 'l') g->log = 1;
        int isb = b[i] == 'B' || b[i] == 'b'; u32 k = i + isb, v = 0, nd = 0;
        while (k < got && b[k] >= '0' && b[k] <= '9' && nd < 4) { v = v * 10 + (u32)(b[k++] - '0'); nd++; }
        if (isb) { if (nd && nd < 3 && v <= 30) { g->kb = v; g->kauto = 0; } }
        else if (nd) { if (!done && v <= 3) g->base = lv[v]; else if (!done && v >= 10 && v <= 40) g->base = v; done = 1; }
        i = k > i ? k : i + 1;
    }
}
static int install(char **pp, const res_cfg *g){
    char *p = *pp; int e = 0; volatile u32 *d = (volatile u32 *)RES_BASE;
    /* is this the firmware we know? */
    if (*(volatile u32 *)0x00130D18 != 0x1F402FD0u || *(volatile u32 *)0x00040666 != 0x170E1781u || SLOT(VEC_ROM, 0x40) != 0x00040666u) return 1;
    if (get_tbr() != VEC_ROM) return 2;
    for (u32 i = 0; i < sizeof resident_bin / 4; i++) d[i] = resident_bin[i];
    for (u32 *q = RES->bss; q < RES->end; q++) *(volatile u32 *)q = 0;
    for (u32 i = 0; i < 0x400; i += 4) *(volatile u32 *)(VEC_RAM + i) = *(volatile u32 *)(VEC_ROM + i);
    flush_caches();
    for (u32 i = 0; i < sizeof resident_bin / 4; i++) if (d[i] != resident_bin[i]) e = 3;
    for (u32 i = 0; i < 0x400; i += 4) if (*(volatile u32 *)(VEC_RAM + i) != *(volatile u32 *)(VEC_ROM + i)) e = 3;
    if (e) return e;
    if (RES->selftest(0x12345678u) != (0x12345678u ^ 0x5A5A5A5Au)) return 4;
    SLOT(VEC_RAM, 0xF0) = (u32)RES->testint;               /* do interrupts work with the table in on-chip RAM? */
    e = vec_test(VEC_RAM, VEC_ROM) != 0x600DF00Du;
    SLOT(VEC_RAM, 0xF0) = SLOT(VEC_ROM, 0xF0);
    if (e) return 5;
    RES->cfg->base = g->base; RES->cfg->kb = g->kb; RES->cfg->kauto = g->kauto; RES->cfg->cap = g->cap;
    p = line(p, "base          ", g->base); p = line(p, "B (auto: 10)  ", g->kb); p = line(p, "auto          ", g->kauto); *pp = p;
    SLOT(VEC_RAM, 0x40) = (u32)RES->hook;
    if (SLOT(VEC_RAM, 0x40) != (u32)RES->hook) return 6;
    set_tbr(VEC_RAM);
    return 0;
}
int app_main(u32 from, const char *dir){
    u32 st[8]; char *p = TXT, *q; int e; static char err[] = "ERROR 0"; res_cfg g;
    int on = get_tbr() == VEC_RAM && RES->magic == RES_MAGIC;
    if (!CARD_ready()) return on ? 1 : -1;
    config(&g, CL_DIR(from, dir));
    if (g.log) {
        CARD_begin(CARD_BUSY);
        while (name[10] < '9' && CF_stat(name, st) == 0) name[10]++;
        CARD_end(~CARD_BUSY);
        fl[10] = fm[11] = name[10];
    }
    if (on) { if (g.log) report(); if (!CL_BUTTON(from)) message("PEAKING ON"); return 1; }
    p = put(p, "Classic Lantern D700 - peaking 8, install\r\n"); p = line(p, "ms clock      ", CL_CLOCK_MS); q = p;
    p = put(p, "starting\r\n"); if (g.log) save_file(name, TXT, (u32)(p - TXT));       /* if the camera stops, this is what we find */
    p = q; e = install(&p, &g);
    p = line(p, "result        ", (u32)e); p = line(p, "tbr           ", get_tbr());
    if (g.log || e) save_file(name, TXT, (u32)(p - TXT));
    if (CL_BUTTON(from)) return e ? -e : 1;                /* loaded with OK, screen off: Live View will show a white square */
    err[6] = (char)('0' + e); message(e ? err : "PEAKING ON");
    return e ? -e : 1;
}
