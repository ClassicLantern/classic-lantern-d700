#!/usr/bin/env python3
"""Builds a Classic Lantern D700 app or the launcher. Needs fr30-elf-gcc (see ../toolchain). GPL-3.0-or-later.

    mkapp.py OUT.BIN file.c ... [--resident START-END]     START-END: on-chip RAM where the app stays, inside 6800B9A0-68010000
    mkapp.py OUT.BIN launcher.c --launcher
"""
import sys, os, re, struct, subprocess, tempfile
h = os.path.dirname(os.path.abspath(__file__)); t = tempfile.mkdtemp(); o = []
CF = '-O2 -fno-tree-loop-distribute-patterns -fno-delayed-branch -ffreestanding -fno-builtin -nostdlib -Wall'.split()
def run(*a):
    r = subprocess.run(a, capture_output=True, text=True)
    if r.returncode: sys.exit(r.stderr)
    return r.stdout
args, res, launcher, i = [], (0, 0), False, 1
while i < len(sys.argv):
    if sys.argv[i] == '--resident': i += 1; res = tuple(int(x, 16) for x in sys.argv[i].split('-'))
    elif sys.argv[i] == '--launcher': launcher = True
    else: args.append(sys.argv[i])
    i += 1
if len(args) < 2: sys.exit(__doc__)
if res != (0, 0) and not (len(res) == 2 and 0x6800B9A0 <= res[0] < res[1] <= 0x68010000 and not (res[0] | res[1]) & 3): sys.exit('--resident: not inside 6800B9A0-68010000')
own = os.path.dirname(os.path.abspath(args[1])); crt, ld = (f'{own}/launcher_crt.s', f'{own}/launcher.ld') if launcher else (f'{h}/app_crt.s', f'{h}/app.ld'); OUT = args[0]
for i, c in enumerate(args[1:]): run('fr30-elf-gcc', *CF, '-c', c, '-o', f'{t}/{i}.o'); o.append(f'{t}/{i}.o')
for i, s in enumerate((crt, f'{h}/lib.s')): run('fr30-elf-as', s, '-o', f'{t}/s{i}.o'); o.append(f'{t}/s{i}.o')
run('fr30-elf-gcc', '-nostdlib', '-Wl,--no-warn-rwx-segments', '-Wl,--defsym=__cl_res_start=%#x,--defsym=__cl_res_end=%#x' % res, '-T', ld, '-o', f'{t}/a.elf', *o)
d = run('fr30-elf-objdump', '-d', f'{t}/a.elf')
if re.search(r'ldi:\d+\s+#?[0-9a-fx]+,(r\d+)\n[^\n]*\taddn?\s+\1,\1\n', d): sys.exit('known GCC bug pattern found')
open(OUT + '.lst', 'w').write(d)
if subprocess.run([sys.executable, f'{h}/check_flags.py', OUT + '.lst']).returncode: sys.exit('GCC delay-slot bug found')
run('fr30-elf-objcopy', '-O', 'binary', f'{t}/a.elf', f'{t}/a.bin'); b = open(f'{t}/a.bin', 'rb').read(); b += bytes(-len(b) % 4)
s = sum(struct.unpack(f'>{len(b)//4}I', b)) & 0xffffffff
open(OUT, 'wb').write(struct.pack('>4I', 0x44374150, len(b), s, 0) + b); print(OUT, len(b) + 16, 'bytes'); open(OUT + '.lst', 'w').write(d)
