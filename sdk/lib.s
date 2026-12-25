/* Copyright (C) 2026 Classic Lantern contributors. GPL-3.0-or-later. */
 .section .text.lib,"ax"
 .global flush_caches
flush_caches:                 /* data cache register 0x3E3, instruction cache register 0x3E7: flush */
 ldi:20 #0x3e3,r0
 borl #2,@r0
 ldi:20 #0x3e7,r0
 borl #2,@r0
 nop
 nop
 ret
 .global cl_dly_tsk
cl_dly_tsk:                   /* R4 = ms. System call -0x55, exactly as the firmware does it */
 ldi:8 #0xab,r12
 extsb r12
 int #0x40
 nop
 ret
 .global img_refresh
img_refresh:                  /* 0x9F0282AD bit 3 + event flag 0x11 bit 3: same as firmware 0x2175B8 */
 ldi:32 #0x9F0282AD,r0
 borl #8,@r0
 ldi:8 #0x11,r4
 ldi:8 #8,r5
 ldi:8 #0xd0,r12
 extsb r12
 int #0x40
 nop
 ret
/* u32 poke_test(u32 addr, u32 v, u32 a2, u32 *seen2): with interrupts masked, writes v at addr, reads it back,
   reads a2 meanwhile (to detect mirrored memory) and restores the old value. */
 .global poke_test
poke_test:
 mov ps,r0
 stilm #16                   /* 0-15 cannot be set from here: the CPU adds 16 */
 ld @r4,r1
 ld @r6,r2
 st r5,@r4
 nop
 nop
 ld @r4,r3
 ld @r6,r12
 st r1,@r4
 mov r0,ps
 st r12,@r7
 mov r3,r4
 ret
