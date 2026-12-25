/* Launcher, first instructions. The loader leaves the launcher where every app goes, so it moves itself out of the way, to the end of
   the same buffer, and goes on there. This part works at any address. r4 = from, kept.
   Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later. */
 .section .text.start,"ax"
 .global _start
_start:
 ldi:32 #0x9EE0B0B0,r0         /* where the loader put us: CL_APP_BASE + 16 */
 ldi:32 #_start,r1
 ldi:32 #__end,r2
1: ld @r0,r3
 addn #4,r0
 st r3,@r1
 addn #4,r1
 cmp r2,r1
 bne 1b
 ldi:20 #0x3e3,r0              /* flush both caches, as flush_caches does */
 borl #2,@r0
 ldi:20 #0x3e7,r0
 borl #2,@r0
 nop
 nop
 ldi:32 #app_main,r12
 jmp @r12
