/* The app is linked at the fixed address CL_APP_BASE+16. After the first jump come three words that the launcher reads: a mark and
   the memory where the app stays after it returns (0, 0 = nowhere); mkapp.py --resident sets them.
   Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later. */
 .section .text.start,"ax"
 .global _start
_start:
 ldi:32 #app_main,r12
 jmp @r12
 .long 0x52455331, __cl_res_start, __cl_res_end
