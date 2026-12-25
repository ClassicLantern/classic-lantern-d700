/* The app is linked at the fixed address CL_APP_BASE+16. Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later. */
 .section .text.start,"ax"
 .global _start
_start:
 ldi:32 #app_main,r12
 jmp @r12
