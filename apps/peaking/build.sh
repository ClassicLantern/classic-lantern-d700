#!/bin/sh
# Builds build/PEAKING.BIN. Needs fr30-elf-gcc in PATH (see ../../toolchain).   GPL-3.0-or-later
set -e
cd "$(dirname "$0")"; O=build; mkdir -p $O
fr30-elf-gcc -Os -fno-tree-loop-im -fno-tree-loop-distribute-patterns -fno-delayed-branch -ffreestanding -fno-builtin -nostdlib -Wall -Wextra -Werror -c resident.c -o $O/resident.o
fr30-elf-as resident.s -o $O/entry.o
fr30-elf-gcc -nostdlib -Wl,--no-warn-rwx-segments -T resident.ld -o $O/resident.elf $O/entry.o $O/resident.o
fr30-elf-objdump -d $O/resident.elf > $O/resident.lst; fr30-elf-objcopy -O binary $O/resident.elf $O/resident.bin
python3 ../../sdk/check_flags.py $O/resident.lst
python3 - $O <<'P'
import sys,struct,re
o=sys.argv[1]; b=open(o+'/resident.bin','rb').read(); b+=bytes(-len(b)%4)
if re.search(r'ldi:\d+\s+#?[0-9a-fx]+,(r\d+)\n[^\n]*\taddn?\s+\1,\1\n',open(o+'/resident.lst').read()): sys.exit('known GCC bug pattern found')
l=open(o+'/resident.lst').read(); l=l[l.index('<res_hook>:'):]          # before it there are only addresses
if re.search(r'\tcall(:d)? [0-9a-f]{8} ',l): sys.exit('short call: this linker miscalculates them')
for m in re.finditer(r'\tb\w+(:d)? ([0-9a-f]{8}) ',l):
    if not 0x6800B9A0<=int(m[2],16)<0x6800B9A0+len(b): sys.exit('branch out of the program: '+m[0])
open(o+'/resident_bin.h','w').write('static const u32 resident_bin[] = {'+','.join('0x%08Xu'%v for v in struct.unpack('>%dI'%(len(b)//4),b))+'};\n'); print('resident',len(b),'bytes')
P
python3 ../../sdk/mkapp.py $O/PEAKING.BIN peaking.c tbr.s --resident 6800B9A0-68010000
