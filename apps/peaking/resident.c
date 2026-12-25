/* Classic Lantern D700 peaking, resident part: the algorithm of Classic Lantern D600 (apps/peaking/peak.h, v26).
   Same criterion, same thresholds, same marks. What changes is how it is stored and computed, to fit in the 18 KB
   of free on-chip RAM: the marks are a bitmap of 2x2 cells instead of lists, the global noise is the sum of the
   brightness zones, groups of 4 pixels without big steps are skipped at once, and each image gives the
   noise of one row in four (the thresholds change every 4 rounds, with the same samples as in the D600).
     step = |p[x+1]-p[x]| or |p[y+1]-p[y]|;  range = max - min of the 8 pixels around it, in that direction.
     Marked if step > T(brightness), it is the largest of the 7 steps and it is >= 60 % of the range.
     T = base + 2 * max(median of the steps, kb/10 * noise of the brightness zone).
   Low light, only on the D700. Black pixels show no noise, so they hide it: in the zone 0 (nearly black) the threshold of the D600 falls to
   the minimum and the noise of its brighter pixels gets marked, and the strength, chosen from the whole image, can be too low. Here noise
   is recognised by the FLOOR: the lowest noise among the zones 1-4 (brightness 32-159). Detail raises one zone or another; noise raises
   all of them. If there is noise:
   - the strength is at least 20 or 30; with a lot of it, 20 or 25 is enough because of the last rule;
   - a zone with few samples takes the highest threshold of its nearest zones, and inside zone 0 the threshold goes up to that of zone 1;
   - only the marks with 2 more (3 with a lot of noise) in the 7x7 cells around are painted. Noise gives loose marks, edges give lines.
   Without noise, everything is as in the D600.
   Runs inside the Live View task, once per image, just before the firmware asks for the screen to be refreshed.
   No system calls and no firmware functions.   GPL-3.0-or-later. Copyright (C) 2026 Classic Lantern contributors. */
#include "resident.h"
#define W IMG_W
#define PAINT_MAX 18              /* ms of painting per image; the camera leaves at least 31 ms free after the usual work */
#define Y0 2                      /* cell rows: image rows 4..474, as in the D600 */
#define Y1 238
#define HB 64
#define NB 8
#define MINB 800
#define CAP_EVERY 64
#define BUDGET 25                 /* ms of analysis per image: measured on the camera, 25 does not slow Live View down and 40 does (10-15 %) */
#define BUDGET_MIN 6
#define KEEP 16
#define NOISE 119                 /* floor, in hundredths of a step (lower quartile): there is noise */
#define NOISE2 181
#define MUCH 5                    /* median of the steps: a lot of noise */
#define VERYMUCH 9
res_stat res_st;
res_cfg res_conf;
u32 res_map[PK_ROWS * PK_WPR];
static u32 row[321];              /* the row being analysed and the one below */
static u16 bh[NB][HB];            /* steps per brightness zone; a whole image gives 37288 samples at most */
static u8 Tb[256];                /* threshold for each brightness */
static u32 list[161], hits[32];               /* words of the row with some big step */
static u32 hn, next, pass, hpass, busy, low;

u32 res_selftest(u32 v){ return (v ^ 0x5A5A5A5Au) + res_st.frames; }
void copy_rows(const u32 *src, u32 *dst);
u32 *filter_row(u32 *mid, u32 *list, const u32 *k);

static __attribute__((noinline)) u32 udiv(u32 a, u32 b){ u32 q = 0, r = 0; for (int i = 0; i < 32; i++) { r = r << 1 | a >> 31; a <<= 1; q <<= 1; if (r >= b) { r -= b; q |= 1; } } return q; }
static inline u32 ab(int x){ int s = x >> 31; return (u32)((x ^ s) - s); }
u32 *pixels(const u32 *list, const u32 *end, const u8 *Tb, u32 *hits);
void mark_hits(const u32 *hits, const u32 *end, const u32 *ctx);
void noise_row(const u32 *q, const u32 *end, u16 *bh);
static u32 kk[2];                                          /* for filter_row; follows the lowest threshold */
static void set_kk(void){ u32 t = res_st.T, k = t >= 32 ? 32 : t >= 16 ? 16 : t >= 8 ? 8 : 4; kk[0] = k * 0x01010101u; kk[1] = (256 - 2 * k) * 0x01010101u; }
static __attribute__((noinline)) void scan(u32 y, int noise){                        /* y = cell row = image row / 2 */
    const u8 *src = (const u8 *)(IMG_SRC + y * 2 * W); u32 *m = res_map + y * PK_WPR;
    for (int i = 0; i < PK_WPR; i++) m[i] = 0;
    if (!(src[W / 4] | src[W / 2] | src[3 * W / 4])) return;                     /* black band */
    copy_rows((const u32 *)src, row);
    const u32 *e = filter_row(row + 80, list, kk);
    if (noise) { noise_row(row + 1, row + 159, bh[0]); hn += 158; }              /* one pixel in four */
    const u32 ctx[4] = { (u32)row, (u32)Tb, (u32)src, (u32)m };
    for (const u32 *w = list; w < e; w += 8) {             /* 8 words at a time: hits is small */
        const u32 *he = pixels(w, w + 8 < e ? w + 8 : e, Tb, hits);
        mark_hits(hits, he, ctx);
    }
}
/* after 4 rounds: new thresholds, exactly as pk_frame and pk_bins do in the D600 */
static void thresholds(void){
    res_stat *st = &res_st; u32 half = hn >> 1, acc = 0, med = 0, kb, few = 0, floor = 9999, T, q[NB];
    if (hn) { for (; med < HB - 1; med++) { for (int b = 0; b < NB; b++) acc += bh[b][med]; if (acc > half) break; } } else med = 2;
    for (u32 b = 0; b < NB; b++) {                         /* lower quartile of each zone, in hundredths */
        u16 *c = bh[b]; u32 n = 0, ac = 0, i = 0; int q100;
        for (int k = 0; k < HB; k++) n += c[k];
        q[b] = 0;
        if (n >= MINB) {
            while (i < HB - 1 && (ac + c[i]) * 4 < n) { ac += c[i]; i++; }
            q100 = (int)(i * 100) + (int)udiv((n - ac * 4) * 100, (c[i] ? c[i] : 1) * 4) - 50;
            if (q100 > 0) q[b] = q100;
            if (b >= 1 && b <= 4 && q[b] < floor) floor = q[b];
        } else few |= 1u << b;
        for (int k = 0; k < HB; k++) c[k] = 0;
    }
    kb = res_conf.kb;
    if (res_conf.kauto) {
        kb = med <= 1 ? 10 : med == 2 ? 20 : med < MUCH ? 30 : med < VERYMUCH ? 20 : 25;
        if (med < MUCH && floor >= NOISE) { if (floor >= NOISE2) kb = 30; else if (kb < 20) kb = 20; }
    }
    st->med = med; st->T = T = res_conf.base + 2 * med; st->kbe = kb;
    low = 0;
    if (kb && floor >= NOISE) low = 2;
    if (kb && med >= MUCH) low = 3;
    for (u32 b = 0; b < NB; b++) {
        u32 m = udiv(udiv(q[b] * 211 + 5000, 10000) * kb + 5, 10);
        st->Tbin[b] = res_conf.base + 2 * (m > med ? m : med);
    }
    for (int b = 0; b < NB; b++) {
        u32 Tz = st->Tbin[b], up = 0;
        if (low && few >> b & 1) {
            int i = b, j = b;
            while (i >= 0 && few >> i & 1) i--;
            while (j < NB && few >> j & 1) j++;
            if (i >= 0 && st->Tbin[i] > Tz) Tz = st->Tbin[i];
            if (j < NB && st->Tbin[j] > Tz) Tz = st->Tbin[j];
        }
        if (Tz > 255) Tz = 255;
        if (b == 1 && low && Tz > Tb[31]) up = Tz - Tb[31];            /* zone 0 was done with one threshold: now it goes up to this one */
        for (int i = 0; i < 32; i++) {
            Tb[b * 32 + i] = (u8)Tz;
            if (up) Tb[i] = (u8)(Tb[i] + (up * (i < 24 ? i + 8 : 32) >> 5));
        }
    }
    hn = 0; set_kk();
}
/* 1 if the cell (row y, column c) has at least need marked cells more in the 7x7 around it */
static __attribute__((noinline)) int company(int y, int c, int need){
    static const signed char order[7] = { 0, -1, 1, -2, 2, -3, 3 };       /* nearest first: edges are accepted soon */
    int i = c >> 5, b = c & 31, s = 28 - b; u32 w;
    for (int k = 0; k < 7; k++) {
        int d = order[k]; const u32 *m;
        if ((u32)(y + d) >= PK_ROWS) continue;
        m = res_map + (y + d) * PK_WPR + i;
        if (b >= 3 && s >= 0) w = m[0] >> s & 0x7F;                       /* the 7 columns are in one word, nearly always */
        else if (s < 0) w = (m[0] << -s | (i < PK_WPR - 1 ? m[1] >> (32 + s) : 0)) & 0x7F;
        else w = (m[0] >> s | (i ? m[-1] << (4 + b) : 0)) & 0x7F;
        for (; w; w &= w - 1) if (--need < 0) return 1;                   /* the cell itself is one of them */
    }
    return 0;
}
static __attribute__((noinline)) u32 paint(u32 t0){
    u32 n = 0;
    for (u32 y = Y0; y < Y1; y++) {
        const u32 *m = res_map + y * PK_WPR;
        volatile u16 *Y = (volatile u16 *)(IMG_SRC + y * 2 * W); volatile u8 *B = (volatile u8 *)(IMG_SRC + IMG_CB + y * 320);
        for (int i = 0; i < PK_WPR; i++) {
            u32 w = m[i], ok = ~0u;
            if (low && w) {                                /* quick yes for most cells of an edge: two neighbours, on two sides */
                u32 a = m[i - PK_WPR], b = m[i + PK_WPR], s = w << 1, r = w >> 1;
                a |= a << 1 | a >> 1; b |= b << 1 | b >> 1;
                ok = low > 2 ? 0 : (s & r) | (a & b) | ((s | r) & (a | b));
            }
            for (int c = i * 32; w; c++, w <<= 1) {
                while (!(w >> 28)) { w <<= 4; c += 4; }
                if ((int)w < 0 && ((int)(ok << (c & 31)) < 0 || company(y, c, low))) { Y[c] = 0x5151; Y[c + 320] = 0x5151; B[c] = 90; B[c + (IMG_CR - IMG_CB)] = 240; n++; }
            }
        }
        if (CL_CLOCK_MS - t0 > PAINT_MAX) { res_st.pt_cut++; break; }
    }
    return n;
}
static __attribute__((noinline)) void add(res_gap *g, u32 v){ if (!g->n++ || v < g->min) g->min = v; g->sum += v; if (v > g->max) g->max = v; }
void res_frame(u32 sp){
    static const u8 order[4] = { 0, 2, 1, 3 };
    res_stat *st = &res_st; u32 now = CL_CLOCK_MS, t, f, budget, rows = 0;
    if (busy) { st->skip_busy++; return; }
    busy = 1;
    st->sp = sp; st->lvflags = *(volatile u32 *)0x9F0253D8;
    if (st->lvflags & 0x20000000u) { st->skip_out++; busy = 0; return; }         /* video output: another buffer */
    f = st->frames++;
    budget = 20;
    if (f < 15) for (u32 y = 0; y < 24; y++) { volatile u32 *q = (volatile u32 *)(IMG_SRC + (24 + y) * W + 24); for (int x = 0; x < 6; x++) q[x] = y < 3 || y > 20 ? 0x10101010u : 0xEBEBEBEBu; }     /* loaded: first second of Live View */
    if (!f) { st->first = now; st->med = 2; st->T = res_conf.base + 4; for (int i = 0; i < 256; i++) Tb[i] = (u8)st->T; next = Y0; set_kk(); }
    else if (now - st->last_in < 2000) {
        u32 idle = now - st->last_out;
        u32 spare = now - st->last_in;                     /* the camera always keeps KEEP ms of the time between images */
        add(&st->idle, idle);
        add(&st->gap, spare);
        budget = spare > KEEP + BUDGET ? BUDGET : spare > KEEP + BUDGET_MIN ? spare - KEEP : BUDGET_MIN;
        if (idle < 5) budget = BUDGET_MIN;
        if (budget < BUDGET) st->short_cut++;
    }
    if (res_conf.cap && f % CAP_EVERY == 32) {                           /* clean copy of the image, for the log */
        const volatile u32 *s = (const volatile u32 *)IMG_SRC; volatile u32 *d = (volatile u32 *)CAP_BUF; t = CL_CLOCK_MS;
        for (u32 i = IMG_SIZE / 16; i; i--, s += 4, d += 4) { u32 a = s[0], b = s[1], c = s[2], e = s[3]; d[0] = a; d[1] = b; d[2] = c; d[3] = e; }
        st->cap_ms = CL_CLOCK_MS - t; st->caps++;
    }
    t = CL_CLOCK_MS;
    do {
        scan(next, pass == hpass); rows++;
        if ((next += 4) >= Y1) {                           /* rows in 4 interleaved passes: the whole image reacts sooner */
            pass = (pass + 1) & 3; next = Y0 + order[pass];
            if (!pass) { st->rounds++; if (++hpass == 4) { hpass = 0; thresholds(); } }
        }
    } while (rows < Y1 - Y0 && CL_CLOCK_MS - t < budget);  /* at most the whole image */
    if (rows == Y1 - Y0) st->full++;
    t = CL_CLOCK_MS - t; st->an_ms += t; st->an_rows += rows; if (t > st->an_max) st->an_max = t;
    t = CL_CLOCK_MS; st->marks = paint(t); t = CL_CLOCK_MS - t;
    st->pt_ms += t; if (t > st->pt_max) st->pt_max = t;
    if (st->marks > st->marks_max) st->marks_max = st->marks;
    st->last_in = now; st->last_out = CL_CLOCK_MS; busy = 0;
}
