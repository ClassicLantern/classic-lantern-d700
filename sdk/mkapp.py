#!/usr/bin/env python3
"""mkapp.py OUT.BIN file.c ...  Builds an app package. Needs fr30-elf-gcc. GPL-3.0-or-later."""
import sys, os, re, struct, subprocess, tempfile
h = os.path.dirname(os.path.abspath(__file__)); t = tempfile.mkdtemp(); o = []
CF = '-O2 -fno-tree-loop-distribute-patterns -fno-delayed-branch -ffreestanding -fno-builtin -nostdlib -Wall'.split()
def run(*a): return subprocess.run(a, check=True, capture_output=True, text=True).stdout
for i, c in enumerate(sys.argv[2:]): run('fr30-elf-gcc', *CF, '-c', c, '-o', f'{t}/{i}.o'); o.append(f'{t}/{i}.o')
for s in ('app_crt.s', 'lib.s'): run('fr30-elf-as', f'{h}/{s}', '-o', f'{t}/{s}.o'); o.append(f'{t}/{s}.o')
run('fr30-elf-gcc', '-nostdlib', '-Wl,--no-warn-rwx-segments', '-T', f'{h}/app.ld', '-o', f'{t}/a.elf', *o)
d = run('fr30-elf-objdump', '-d', f'{t}/a.elf')
if re.search(r'ldi:\d+\s+#?[0-9a-fx]+,(r\d+)\n[^\n]*\taddn?\s+\1,\1\n', d): sys.exit('known GCC bug pattern found')
open(sys.argv[1] + '.lst', 'w').write(d)
if subprocess.run([sys.executable, f'{h}/check_flags.py', sys.argv[1] + '.lst']).returncode: sys.exit('GCC delay-slot bug found')
run('fr30-elf-objcopy', '-O', 'binary', f'{t}/a.elf', f'{t}/a.bin'); b = open(f'{t}/a.bin', 'rb').read(); b += bytes(-len(b) % 4)
s = sum(struct.unpack(f'>{len(b)//4}I', b)) & 0xffffffff
open(sys.argv[1], 'wb').write(struct.pack('>4I', 0x44374150, len(b), s, 0) + b); print(sys.argv[1], len(b) + 16, 'bytes'); open(sys.argv[1] + '.lst', 'w').write(d)
