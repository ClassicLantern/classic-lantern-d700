/* Classic Lantern D700 SDK: firmware functions (Nikon D700, firmware A 1.04 / B 1.03).
   Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later.
   Addresses are only valid for firmware B 1.03. */
#ifndef CL_D700_H
#define CL_D700_H
typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8;

/* Card functions. Paths: "A:\\FOLDER\\FILE.EXT", 8.3 names. */
typedef int  (*cl_stat_t)(const char *path, void *buf24);           /* 0 = exists; size at buf+0x14 */
typedef int  (*cl_open_t)(const char *path, int mode, int flags);   /* mode 0 = read; fd >= 0 */
typedef int  (*cl_create_t)(const char *path, int flags);           /* create/truncate for writing; fd >= 0 */
typedef int  (*cl_read_t)(int fd, void *buf, u32 len, u32 *done);   /* 0 = ok */
typedef int  (*cl_write_t)(int fd, const void *buf, u32 len, u32 *done);
typedef int  (*cl_close_t)(int fd);
#define CF_stat   ((cl_stat_t)  0x0014EB0A)
#define CF_open   ((cl_open_t)  0x0014E904)
#define CF_create ((cl_create_t)0x0014EA7A)
#define CF_read   ((cl_read_t)  0x0014E95C)
#define CF_write  ((cl_write_t) 0x0014E9B8)
#define CF_close  ((cl_close_t) 0x0014E930)
#define CF_sync   ((int(*)(void))0x0014F0B2)

/* The camera wraps every card access in the settings menu with these. */
#define CARD_ready ((int(*)(void)) 0x0015D176)                      /* 0 = no usable card */
#define CARD_begin ((void(*)(u32)) 0x0015D51E)
#define CARD_end   ((void(*)(u32)) 0x0015D560)
#define CARD_BUSY  0x00200000u

#define CL_CLOCK_MS (*(volatile u32 *)0x68000114)

/* Memory where the loader puts the app: the camera's own buffer for "Load settings". */
#define CL_APP_BASE 0x9EE0B0A0u
#define CL_APP_MAX  0x00070800u
#define CL_APP_MAGIC 0x44374150u          /* "D7AP" */
#define CL_LAUNCHER 0x9EE790A0u           /* the launcher runs from here to the end of the buffer */

/* An app is   int app_main(u32 from, const char *dir)   and returns 1 = stays active, 0 = finished, negative = did not start.
   dir is only valid when the launcher runs the app: use CL_DIR(from, dir), for example "A:\\APPS\\HELLO". */
#define CL_FROM_MENU   0u
#define CL_FROM_BUTTON 1u
#define CL_FROM_LAUNCHER 0x100u           /* added by the launcher */
#define CL_BUTTON(from) (((from) & 0xFF) == CL_FROM_BUTTON)
#define CL_DIR(from, dir) (((from) & CL_FROM_LAUNCHER) ? (dir) : "A:\\D700MOD")

/* On-chip RAM that the firmware never uses: the only place we know for the part of an app that stays active. */
#define CL_RES_BASE 0x6800B9A0u
#define CL_RES_END  0x68010000u
#define CL_RES_MAGIC 0x52455331u          /* "RES1", see app_crt.s */

/* Image layer: menus, playback and Live View. 640x480 planar YCbCr 4:2:0 (Cb and Cr 320x240).
   Seen on the camera: menus are drawn here, not on the palette layer. */
#define IMG_W 640
#define IMG_H 480
#define IMG_CB 0x4B000u
#define IMG_CR 0x5DC00u
#define IMG_SIZE 0x70800u
#define IMG_SRC  0x9EE7B8A0u              /* where the camera draws */
#define IMG_BUF0 0x9E1E28A0u              /* the two buffers the screen shows */
#define IMG_BUF1 0x9E2530A0u
extern void img_refresh(void);            /* asks the display task to show IMG_SRC, as the firmware does */

/* Palette layer: 640x480, one byte per pixel. Off while the menus are shown. */
#define OSD_W 640
#define OSD_H 480
#define OSD_SRC  0x9EDC00A0u              /* where the menus are drawn */
#define OSD_BUF0 0x9E3A48A0u              /* the two buffers the screen shows */
#define OSD_BUF1 0x9E3EF8A0u
enum { PAL_CLEAR = 0, PAL_BLACK = 1, PAL_WHITE = 2, PAL_RED = 3 };

extern int  cl_dly_tsk(u32 ms);
extern void flush_caches(void);
#endif
