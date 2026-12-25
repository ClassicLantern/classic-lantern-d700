/* Resident part: entry points. GPL-3.0-or-later. Copyright (C) 2026 Classic Lantern contributors. */
 .section .text.start,"ax"
 .long 0x44375031, res_hook, res_selftest, res_speed, res_testint, 0, res_st, res_conf, res_map, __bss_start, __res_end
/* Replaces vector 0x40 (all system calls). Interrupt state: @SP = return PC, @(SP+4) = PS.
   Every call goes on to the original handler, except the one made by the Live View task to show a new image. */
 .global res_hook
res_hook:
 st r14,@-r15
 st r13,@-r15
 ld @(r15,8),r14
 ldi:32 #0x00130D1A,r13
 cmp r13,r14
 ld @r15+,r13
 beq 1f
 ldi:32 #0x00040668,r14        /* original handler, after its first instruction (st r14,@-r15), already done */
 jmp @r14
1: ldi:32 #tramp,r14           /* return to our code, in the Live View task */
 st r14,@(r15,4)
 ld @r15+,r14
 reti
tramp:
 st rp,@-r15
 st mdh,@-r15
 st mdl,@-r15
 stm1 (r8,r9,r10,r11,r12,r13,r14)
 stm0 (r0,r1,r2,r3,r4,r5,r6,r7)
 mov r15,r4
 ldi:32 #res_frame,r12
 call @r12
 ldm0 (r0,r1,r2,r3,r4,r5,r6,r7)
 ldm1 (r8,r9,r10,r11,r12,r13,r14)
 ld @r15+,mdl
 ld @r15+,mdh
 ld @r15+,rp
 int #0x40                     /* the system call the firmware wanted; returns here, so it is not caught again */
 ldi:32 #0x00130D1A,r0         /* the firmware loads r0 right there, so it is free */
 jmp @r0
/* used once by the installer to check that interrupts work with the table in on-chip RAM */
res_testint:
 ldi:32 #0x600DF00D,r4
 reti
/* void copy_rows(const u32 *src, u32 *dst): the row at src and the one below (320 words), in order and in groups of 4
   words: this memory is fast only when it is read in sequence (seen on the camera) */
 .global copy_rows
copy_rows:
 ldi:20 #1280,r12
 mov r4,r13
 add r12,r13
 .p2align 2
1:
 ld @r4,r0
 addn #4,r4
 ld @r4,r1
 addn #4,r4
 ld @r4,r2
 addn #4,r4
 ld @r4,r3
 addn #4,r4
 st r0,@r5
 addn #4,r5
 st r1,@r5
 addn #4,r5
 st r2,@r5
 addn #4,r5
 st r3,@r5
 addn #4,r5
 cmp r13,r4
 bne 1b
 ret
/* u32 *filter_row(u32 *mid, u32 *list, const u32 k[2]): writes in list the words of the row in the fast buffer (address
   + 320; mid = middle of the row) with a step >= k to the right or down in any of their 4 pixels; returns the end of the
   list. k is a power of two <= T. For each byte, p' - p + k is in 0..2k-1 only if the step is small, so one 32-bit
   subtraction and a mask test 4 pixels: k[0] = k in the 4 bytes, k[1] = ~(2k-1) in the 4 bytes. The lowest byte out of
   range receives no borrow, so it always shows. (A 1-pixel jump of 256-k or more, 240 of 255, could go unseen.) */
 .global filter_row
filter_row:
 stm1 (r8,r9,r10,r11,r12,r14)
 mov r4,r14
 mov r6,r7
 mov r5,r6
 ld @r7,r5
 addn #4,r7
 ld @r7,r12
 mov r14,r9
 ldi:20 #640,r13
 add r13,r9
 ld @(r14,-320),r2
 .p2align 2
3:
 ld @(r14,-316),r3            /* word 0: w = p0 p1 p2 p3 in r2, next word in r3 */
 mov r2,r8
 lsl #8,r8
 ld @(r14,320),r10            /* same pixels, row below */
 mov r3,r11
 lsr2 #8,r11
 or r11,r8                     /* p1 p2 p3 p4 */
 add r5,r8
 sub r2,r8
 add r5,r10
 sub r2,r10
 or r10,r8
 and r12,r8
 bne 10f
20:
 ld @(r14,-312),r2            /* word 1: w = p0 p1 p2 p3 in r3, next word in r2 */
 mov r3,r8
 lsl #8,r8
 ld @(r14,324),r10            /* same pixels, row below */
 mov r2,r11
 lsr2 #8,r11
 or r11,r8                     /* p1 p2 p3 p4 */
 add r5,r8
 sub r3,r8
 add r5,r10
 sub r3,r10
 or r10,r8
 and r12,r8
 bne 11f
21:
 ld @(r14,-308),r3            /* word 2: w = p0 p1 p2 p3 in r2, next word in r3 */
 mov r2,r8
 lsl #8,r8
 ld @(r14,328),r10            /* same pixels, row below */
 mov r3,r11
 lsr2 #8,r11
 or r11,r8                     /* p1 p2 p3 p4 */
 add r5,r8
 sub r2,r8
 add r5,r10
 sub r2,r10
 or r10,r8
 and r12,r8
 bne 12f
22:
 ld @(r14,-304),r2            /* word 3: w = p0 p1 p2 p3 in r3, next word in r2 */
 mov r3,r8
 lsl #8,r8
 ld @(r14,332),r10            /* same pixels, row below */
 mov r2,r11
 lsr2 #8,r11
 or r11,r8                     /* p1 p2 p3 p4 */
 add r5,r8
 sub r3,r8
 add r5,r10
 sub r3,r10
 or r10,r8
 and r12,r8
 bne 13f
23:
 addn #8,r14
 addn #8,r14
 cmp r9,r14
 bne 3b
 mov r6,r4
 ldm1 (r8,r9,r10,r11,r12,r14)
 ret
10: mov r14,r8
 addn #0,r8
 st r8,@r6
 addn #4,r6
 bra 20b
11: mov r14,r8
 addn #4,r8
 st r8,@r6
 addn #4,r6
 bra 21b
12: mov r14,r8
 addn #8,r8
 st r8,@r6
 addn #4,r6
 bra 22b
13: mov r14,r8
 addn #12,r8
 st r8,@r6
 addn #4,r6
 bra 23b
/* u32 *pixels(const u32 *list, const u32 *end, const u8 *Tb, u32 *hits): exact test of the 4 pixels of each listed word;
   writes in hits the address + 1 of those with a step > T; returns the end. */
 .global pixels
pixels:
 stm1 (r8,r9,r10,r11,r12,r13,r14)
 mov r4,r10
 mov r5,r11
 mov r6,r5
 mov r7,r6
 ldi:32 #639,r13
 ldi:20 #320,r12
 cmp r11,r10
 beq 4f
3: ld @r10,r1
 addn #4,r10
 sub r12,r1
 ldub @r1,r2
 addn #1,r1                    /* pixel 0: a in r2, b = pixel to the right in r3 */
 ldub @r1,r3
 ldub @(r13,r1),r4             /* c = pixel below */
 mov r2,r7
 addn r5,r7
 ldub @r7,r7                   /* T of its brightness */
 mov r3,r8
 mov r7,r9
 subn r2,r8
 addn r7,r9                    /* 2T */
 addn r7,r8                    /* |b-a| > T  <=>  b-a+T > 2T without sign */
 cmp r9,r8
 bhi 10f
 subn r2,r4
 addn r7,r4
 cmp r9,r4
 bhi 10f
20:
 addn #1,r1                    /* pixel 1: a in r3, b = pixel to the right in r2 */
 ldub @r1,r2
 ldub @(r13,r1),r4             /* c = pixel below */
 mov r3,r7
 addn r5,r7
 ldub @r7,r7                   /* T of its brightness */
 mov r2,r8
 mov r7,r9
 subn r3,r8
 addn r7,r9                    /* 2T */
 addn r7,r8                    /* |b-a| > T  <=>  b-a+T > 2T without sign */
 cmp r9,r8
 bhi 11f
 subn r3,r4
 addn r7,r4
 cmp r9,r4
 bhi 11f
21:
 addn #1,r1                    /* pixel 2: a in r2, b = pixel to the right in r3 */
 ldub @r1,r3
 ldub @(r13,r1),r4             /* c = pixel below */
 mov r2,r7
 addn r5,r7
 ldub @r7,r7                   /* T of its brightness */
 mov r3,r8
 mov r7,r9
 subn r2,r8
 addn r7,r9                    /* 2T */
 addn r7,r8                    /* |b-a| > T  <=>  b-a+T > 2T without sign */
 cmp r9,r8
 bhi 12f
 subn r2,r4
 addn r7,r4
 cmp r9,r4
 bhi 12f
22:
 addn #1,r1                    /* pixel 3: a in r3, b = pixel to the right in r2 */
 ldub @r1,r2
 ldub @(r13,r1),r4             /* c = pixel below */
 mov r3,r7
 addn r5,r7
 ldub @r7,r7                   /* T of its brightness */
 mov r2,r8
 mov r7,r9
 subn r3,r8
 addn r7,r9                    /* 2T */
 addn r7,r8                    /* |b-a| > T  <=>  b-a+T > 2T without sign */
 cmp r9,r8
 bhi 13f
 subn r3,r4
 addn r7,r4
 cmp r9,r4
 bhi 13f
23:
 cmp r11,r10
 bne 3b
4: mov r6,r4
 ldm1 (r8,r9,r10,r11,r12,r13,r14)
 ret
10: st r1,@r6
 addn #4,r6
 bra 20b
11: st r1,@r6
 addn #4,r6
 bra 21b
12: st r1,@r6
 addn #4,r6
 bra 22b
13: st r1,@r6
 addn #4,r6
 bra 23b
/* u32 sharp(const u8 *q, int stride, int a3, int a4): q = address of a3. 1 if the step a3->a4 (h) is the largest of the 7
   steps of the window a0..a7 and >= 60 % of its range. Nearest pixels first: most are rejected there. */
 .global sharp
sharp:
 mov r7,r0
 sub r6,r0
 bp 1f
 ldi:8 #0,r1
 sub r0,r1
 mov r1,r0
1: mov r0,r1                   /* r0 = h */
 addn r0,r1                    /* r1 = 2h */
 mov r4,r2
 subn r5,r2                    /* r2 goes down: a2, a1, a0 */
 addn r5,r4
 addn r5,r4                    /* r4 goes up: a5, a6, a7 */
 ldub @r2,r3
 mov r6,r12
 subn r3,r12
 addn r0,r12
 cmp r1,r12
 bhi 9f
 ldub @r4,r13
 mov r7,r12
 subn r13,r12
 addn r0,r12
 cmp r1,r12
 bhi 9f
 cmp r7,r6                     /* r6 = min, r7 = max */
 ble 1f
 mov r6,r12
 mov r7,r6
 mov r12,r7
1:
 cmp r3,r6
 ble 1f
 mov r3,r6
1: cmp r3,r7
 bge 1f
 mov r3,r7
1:
 cmp r13,r6
 ble 1f
 mov r13,r6
1: cmp r13,r7
 bge 1f
 mov r13,r7
1:
 subn r5,r2
 ldub @r2,r12
 subn r12,r3
 addn r0,r3
 cmp r1,r3
 bhi 9f
 mov r12,r3
 cmp r12,r6
 ble 1f
 mov r12,r6
1: cmp r12,r7
 bge 1f
 mov r12,r7
1:
 addn r5,r4
 ldub @r4,r12
 subn r12,r13
 addn r0,r13
 cmp r1,r13
 bhi 9f
 mov r12,r13
 cmp r12,r6
 ble 1f
 mov r12,r6
1: cmp r12,r7
 bge 1f
 mov r12,r7
1:
 subn r5,r2
 ldub @r2,r12
 subn r12,r3
 addn r0,r3
 cmp r1,r3
 bhi 9f
 mov r12,r3
 cmp r12,r6
 ble 1f
 mov r12,r6
1: cmp r12,r7
 bge 1f
 mov r12,r7
1:
 addn r5,r4
 ldub @r4,r12
 subn r12,r13
 addn r0,r13
 cmp r1,r13
 bhi 9f
 mov r12,r13
 cmp r12,r6
 ble 1f
 mov r12,r6
1: cmp r12,r7
 bge 1f
 mov r12,r7
1:
 subn r6,r7                    /* 5h >= 3 (max - min) */
 mov r7,r2
 addn r7,r7
 addn r2,r7
 addn r1,r1
 addn r0,r1
 cmp r7,r1
 blt 9f
 ldi:8 #1,r4
 ret
9: ldi:8 #0,r4
 ret
/* void noise_row(const u32 *q, const u32 *end, u16 *bh): adds to the histogram bh[a>>5][min(|b-a|,63)] the first two
   pixels (a, b) of each word */
 .global noise_row
noise_row:
 ldi:8 #63,r7
1: ld @r4,r0
 addn #4,r4
 mov r0,r1
 lsr2 #8,r1                    /* a */
 lsr2 #0,r0
 extub r0                      /* b */
 sub r1,r0
 bp 2f
 ldi:8 #0,r2
 sub r0,r2
 mov r2,r0
2: lsr #5,r1
 cmp r7,r0
 bls 3f
 mov r7,r0
3: lsl #7,r1
 addn r0,r0
 addn r0,r1
 addn r6,r1
 lduh @r1,r2
 addn #1,r2
 cmp r5,r4
 bne:d 1b
 sth r2,@r1
 ret
/* void mark_hits(const u32 *hits, const u32 *end, const u32 c[4]): the criterion for each listed pixel (address + 1), first to
   the right, then down; marks its 2x2 cell. c = { fast row, Tb, same row in the image, map row } */
 .global mark_hits
mark_hits:
 st rp,@-r15
 stm1 (r8,r9,r10,r11,r14)
 mov r4,r8
 mov r5,r9
 mov r6,r14
 cmp r9,r8
 beq 9f
1: ld @r8,r10
 addn #4,r8
 ld @(r14,0),r0
 addn2 #-1,r10
 ldub @r10,r6                  /* a */
 mov r10,r11
 subn r0,r11                   /* x */
 mov r11,r1
 ldi:20 #632,r2
 addn2 #-3,r1
 cmp r2,r1                     /* only x = 3..634 */
 bnc 8f
 cmp #0,r6
 beq 8f
 ld @(r14,4),r3
 mov r10,r1
 addn r6,r3
 addn #1,r1
 ldub @r3,r3                   /* T */
 ldub @r1,r7                   /* b */
 mov r3,r2
 mov r7,r0
 addn r3,r2
 subn r6,r0
 addn r3,r0
 cmp r2,r0
 bls 2f
 cmp #0,r7
 beq 2f
 mov r10,r4
 ldi:8 #1,r5
 ldi:32 #sharp,r12
 call @r12
 cmp #0,r4
 bne 3f
 ldub @r10,r6
 ld @(r14,4),r3
 addn r6,r3
 ldub @r3,r3
2: ldi:20 #640,r5
 mov r10,r1
 addn r5,r1
 mov r3,r2
 ldub @r1,r7                   /* c */
 addn r3,r2
 mov r7,r0
 subn r6,r0
 addn r3,r0
 cmp r2,r0
 bls 8f
 cmp #0,r7
 beq 8f
 ld @(r14,8),r4
 addn r11,r4
 ldi:32 #sharp,r12
 call @r12
 cmp #0,r4
 beq 8f
3: lsr #1,r11                  /* cell; bit 31 = first */
 ld @(r14,12),r0
 mov r11,r1
 lsr #5,r1
 lsl #2,r1
 addn r1,r0
 ldi:32 #0x80000000,r2
 lsr r11,r2
 ld @r0,r3
 or r2,r3
 st r3,@r0
8: cmp r9,r8
 bne 1b
9: ldm1 (r8,r9,r10,r11,r14)
 ld @r15+,rp
 ret
