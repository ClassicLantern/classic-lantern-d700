/* Classic Lantern D700 peaking: layout shared by the resident part and its installer.
   GPL-3.0-or-later. Copyright (C) 2026 Classic Lantern contributors. */
#ifndef RESIDENT_H
#define RESIDENT_H
#include "../../sdk/d700.h"
#define RES_BASE  0x6800B9A0u     /* free on-chip RAM: the firmware never touches it above 0x6800B987 */
#define RES_END   0x6800FC00u
#define VEC_RAM   0x6800FC00u     /* copy of the interrupt table (1 KB, aligned) */
#define VEC_ROM   0x000EFC00u
#define VEC_SLOT(n) (0x3FCu - 4u * (n))
#define RES_MAGIC 0x44375031u     /* "D7P1" */
#define PK_ROWS 240
#define PK_WPR  10                /* 320 cells of 2x2 pixels = 10 words per row */
#define CAP_BUF CL_APP_BASE       /* a clean Live View image is kept here for the log */
typedef struct { u32 n, sum, min, max; } res_gap;
typedef struct {
    u32 frames, first, last_in, last_out;         /* clock in ms */
    res_gap gap[2];                               /* interval between images with the safe / long budget */
    u32 limit;                                    /* budget chosen, ms */
    res_gap idle;                                 /* time the camera leaves free between our work and the next image */
    u32 an_ms, an_rows, an_max, rounds, full;     /* analysis; a round = the whole image; full = done in one go */
    u32 pt_ms, pt_max, marks, marks_max, pt_cut;  /* painting */
    u32 skip_out, skip_busy, short_cut, caps, cap_ms;
    u32 med, kbe, T, Tbin[8], sp, lvflags;
} res_stat;
typedef struct { u32 base, kb, kauto, cap, log; } res_cfg;  /* same meaning as in the D600 */
typedef struct {
    u32 magic;
    void *hook;
    u32 (*selftest)(u32);
    u32 (*speed)(u32);
    void *testint;
    u32 spare;
    res_stat *st;
    res_cfg *cfg;
    u32 *map;
    u32 *bss, *end;
} res_head;
#define RES ((volatile res_head *)RES_BASE)
#endif
