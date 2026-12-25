/* GPL-3.0-or-later. Copyright (C) 2026 Classic Lantern contributors. */
 .section .text.tbr,"ax"
 .global get_tbr, set_tbr, vec_test
get_tbr:
 mov tbr,r4
 ret
set_tbr:                      /* one instruction: there is never a half-changed table */
 mov r4,tbr
 nop
 nop
 ret
vec_test:                     /* r4 = table to try, r5 = table to go back to; interrupts masked meanwhile */
 mov ps,r0
 stilm #16
 mov r4,tbr
 nop
 nop
 ldi:8 #0,r4
 int #0xF0
 nop
 mov r5,tbr
 nop
 nop
 mov r0,ps
 ret
