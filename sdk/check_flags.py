#!/usr/bin/env python3
"""check_flags.py FILE.lst ...  Looks for the delay-slot bug of fr30 GCC: a compare whose result is overwritten before any
branch uses it. GPL-3.0-or-later."""
import re, sys
# instructions that change the flags (N Z V C), and the ones that use them
SET = re.compile(r'^(cmp2?|add|add2|addc|sub|subc|and[hb]?|or[hb]?|eor[hb]?|lsl2?|lsr2?|asr2?|btst[lh]|mul[uh]*|div\d\w*|int|reti|andccr|orccr)$')
COND = re.compile(r'^b(eq|ne|c|nc|n|p|v|nv|lt|ge|le|gt|ls|hi)(:d)?$')
# functions written by hand in assembly: they do use the flags of sub, add, ...
ASM = {'res_hook', 'tramp', 'res_testint', 'copy_rows', 'filter_row', 'pixels', 'sharp', 'mark_hits', 'noise_row', 'next_step', 'get_tbr', 'set_tbr', 'vec_test', 'poke_test', 'flush_caches', 'cl_dly_tsk', 'img_refresh', '_start', 'start', 'entry'}
def scan(path):
    ins, fn, asm = [], '', set()
    for l in open(path):
        m = re.match(r'([0-9a-f]+) <([^>]+)>:', l)
        if m: fn = m[2]
        m = re.match(r'\s*([0-9a-f]+):\t[0-9a-f ]+\t(\S+)(?:\s+(.*))?$', l.rstrip('\n'))
        if m: ins.append((int(m[1], 16), m[2], (m[3] or '').strip(), fn))
    bad = 0; at = {x[0]: i for i, x in enumerate(ins)}
    for i, (a, op, arg, f) in enumerate(ins):          # 1: a compare overwritten before any branch uses it
        if not re.match(r'^(cmp2?|btst[lh])$', op): continue
        for b, o2, g2, _ in ins[i + 1:i + 12]:
            if COND.match(o2) or re.match(r'^(ret|jmp|call|bra|reti)(:d)?$', o2) or o2.startswith('.'): break
            if SET.match(o2): bad += 1; print('%s: %s %x %s %s  overwritten at %x by %s %s' % (path, f, a, op, arg, b, o2, g2)); break
    # 2: a conditional branch that uses flags which do not come from a compare (compiled C always compares first)
    state = [set() for _ in ins]; work = []
    def flow(i, s):
        if i < len(ins) and not s <= state[i]: state[i] |= s; work.append(i)
    for i, x in enumerate(ins):
        if i == 0 or ins[i - 1][3] != x[3]: flow(i, {'entry'})
    while work:
        i = work.pop(); a, op, arg, f = ins[i]; s = state[i]
        if re.match(r'^(cmp2?|btst[lh])$', op): s = {'cmp'}
        elif SET.match(op): s = {'%s at %x' % (op, a)}
        base = op.split(':')[0]
        t = re.match(r'(?:0x)?([0-9a-f]{6,8})\b', arg)
        if COND.match(op) or base == 'bra':
            if t and int(t[1], 16) in at: flow(at[int(t[1], 16)], s)
            if base == 'bra' and not op.endswith(':d'): continue
        if base == 'jmp':                               # ldi:32 #target,r0 / jmp @r0
            for j in range(i - 1, max(i - 4, -1), -1):
                m = re.match(r'0x([0-9a-f]+),(r\d+)', ins[j][2])
                if m and ins[j][1] == 'ldi:32' and m[2] in arg and int(m[1], 16) in at: flow(at[int(m[1], 16)], s); break
            if not op.endswith(':d'): continue
        if base in ('ret', 'reti'): continue
        if base == 'call': s = {'call at %x' % a}
        if i + 1 < len(ins) and ins[i + 1][3] == f: flow(i + 1, s)
    for i, (a, op, arg, f) in enumerate(ins):
        if COND.match(op) and f not in ASM and '-0x' not in f:     # name-0x..: the address table at the start
            w = [x for x in state[i] if x not in ('cmp',)]
            if w: bad += 1; print('%s: %s %x %s  uses flags from: %s' % (path, f, a, op, ', '.join(sorted(w))))
    return bad
if __name__ == '__main__': sys.exit(1 if sum([scan(p) for p in sys.argv[1:]]) else 0)
