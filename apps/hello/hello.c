/* Classic Lantern D700 example app: "hello world", second version.
   1. saves the menu image as LOGS\SCRn.BIN   2. shows a box for 5 seconds and puts back what was there
   3. writes LOGS\RUNn.TXT: display state, memory speed and a checksum map of RAM (read only).
   Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later. */
#include "../../sdk/d700.h"
#define X0 60
#define Y0 60
#define BW 520
#define BH 120
#define SAVE ((u8 *)(CL_APP_BASE + 0x10000))      /* 3 x 93600 bytes */
#define TXT  ((char *)(CL_APP_BASE + 0x60000))    /* text of the log */

typedef struct { u8 y, cb, cr; } col;
static const col BLACK = {16,128,128}, WHITE = {235,128,128}, RED = {0x4D,0x55,0xFF};
static const struct { char c; u8 r[7]; } font[] = {
 {'A',{14,17,17,31,17,17,17}},{'C',{14,17,16,16,16,17,14}},{'D',{30,17,17,17,17,17,30}},{'E',{31,16,16,30,16,16,31}},
 {'H',{17,17,17,31,17,17,17}},{'I',{14,4,4,4,4,4,14}},{'L',{16,16,16,16,16,16,31}},{'N',{17,25,21,19,17,17,17}},
 {'O',{14,17,17,17,17,17,14}},{'R',{30,17,17,30,20,18,17}},{'S',{15,16,16,14,1,1,30}},{'T',{31,4,4,4,4,4,4}},
 {'W',{17,17,17,21,21,27,17}},{'0',{14,17,19,21,25,17,14}},{'7',{31,1,2,4,8,8,8}},
};
static const u32 layer[3] = { IMG_SRC, IMG_BUF0, IMG_BUF1 };

static void fill(u8 *p, int stride, int w, int h, u8 v){ for (; h > 0; h--, p += stride) { volatile u8 *q = p; for (int i = 0; i < w; i++) q[i] = v; } }
static void rect(u8 *b, int x, int y, int w, int h, col c){      /* even coordinates and sizes */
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
static char *put(char *p, const char *s){ while (*s) *p++ = *s++; return p; }
static char *hex(char *p, u32 v){ for (int i = 28; i >= 0; i -= 4) *p++ = "0123456789ABCDEF"[(v >> i) & 15]; return p; }
static char *line(char *p, const char *n, u32 v){ p = put(p, n); p = hex(p, v); return put(p, "\r\n"); }
static int save_file(const char *name, const void *b, u32 n){
    u32 done = 0; int e = -1, fd = CF_create(name, 0);
    if (fd >= 0) { e = CF_write(fd, b, n, &done); CF_close(fd); if (done != n) e = -1; }
    return e;
}
static u32 rd32(u32 a, u32 n){ volatile u32 *p = (volatile u32 *)a; u32 s = 0; while (n--) s += *p++; return s; }
static u32 rd8(u32 a, u32 n){ volatile u8 *p = (volatile u8 *)a; u32 s = 0; while (n--) s += *p++; return s; }

void app_main(u32 from){
    (void)from;
    static char run[] = "A:\\LOGS\\RUN1.TXT", scr[] = "A:\\LOGS\\SCR1.BIN";
    u32 st[8], t; int e = -1;
    if (!CARD_ready()) return;
    CARD_begin(CARD_BUSY);
    while (run[11] < '9' && CF_stat(run, st) == 0) run[11]++;
    scr[11] = run[11];
    e = save_file(scr, (void *)IMG_SRC, IMG_SIZE);
    CF_sync();
    CARD_end(~CARD_BUSY);

    copy(1);
    t = CL_CLOCK_MS;
    for (int n = 0; n < 50; n++) {
        for (int k = 0; k < 3; k++) {
            u8 *b = (u8 *)layer[k];
            if (n == 0) { rect(b, X0, Y0, BW, BH, RED); rect(b, X0 + 4, Y0 + 4, BW - 8, BH - 8, BLACK); }
            text(b, X0 + 20, Y0 + 20, 4, "CLASSIC LANTERN D700");
            text(b, X0 + 122, Y0 + 68, 4, "HELLO WORLD");
        }
        if (n == 0) img_refresh();
        cl_dly_tsk(100);
    }
    t = CL_CLOCK_MS - t;

    char *p = TXT;
    p = put(p, "Classic Lantern D700 - hello world 2\r\n");
    p = line(p, "ms shown      ", t);
    p = line(p, "screen file   ", (u32)e);
    p = line(p, "display flags ", *(volatile u32 *)0x9F0282AC);
    p = line(p, "image source  ", *(volatile u32 *)0x9F0282DC);
    p = line(p, "image buffer  ", *(volatile u32 *)0x9F0282D8);
    p = line(p, "stack         ", (u32)__builtin_frame_address(0));
    t = CL_CLOCK_MS; rd32(IMG_SRC, 0x10000);  p = line(p, "ms 64K words  ", CL_CLOCK_MS - t);
    t = CL_CLOCK_MS; rd8(IMG_SRC, 0x40000);   p = line(p, "ms 256K bytes ", CL_CLOCK_MS - t);
    t = CL_CLOCK_MS; fill(SAVE + 0x46000, 0, 0x4000, 4, 0); p = line(p, "ms 64K writes ", CL_CLOCK_MS - t);
    t = CL_CLOCK_MS; for (volatile u32 i = 0; i < 100000; i++) ; p = line(p, "ms 100K loops ", CL_CLOCK_MS - t);
    p = put(p, "RAM map, 64 KB blocks, one word in 16\r\n");
    for (u32 a = 0x9C000000u; a < 0xA0000000u; a += 0x10000) {
        u32 h = 0;
        for (u32 o = 0; o < 0x10000; o += 64) h = h * 31 + *(volatile u32 *)(a + o);
        if (!(a & 0x7FFFF)) { p = put(p, "\r\n"); p = hex(p, a); }
        *p++ = ' '; p = hex(p, h);
    }
    p = put(p, "\r\n");

    copy(0);
    img_refresh();
    if (!CARD_ready()) return;
    CARD_begin(CARD_BUSY);
    save_file(run, TXT, (u32)(p - TXT));
    CF_sync();
    CARD_end(~CARD_BUSY);
}
