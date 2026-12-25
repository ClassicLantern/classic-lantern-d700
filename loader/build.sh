#!/bin/sh
# Builds build/loader.bin, the code that goes into the firmware. Needs fr30-elf-gcc in PATH (see ../toolchain).   GPL-3.0-or-later
set -e; cd "$(dirname "$0")"; mkdir -p build
fr30-elf-gcc -O2 -fno-tree-loop-distribute-patterns -fno-delayed-branch -ffreestanding -fno-builtin -nostdlib -Wall -Wextra -Werror -c loader.c -o build/loader.o
fr30-elf-as entry.s -o build/entry.o; fr30-elf-as ../sdk/lib.s -o build/lib.o
fr30-elf-gcc -nostdlib -Wl,--no-warn-rwx-segments -T loader.ld -o build/loader.elf build/entry.o build/loader.o build/lib.o
fr30-elf-objcopy -O binary build/loader.elf build/loader.bin; fr30-elf-objdump -d build/loader.elf > build/loader.lst
python3 ../sdk/check_flags.py build/loader.lst; fr30-elf-nm build/loader.elf | grep keys_hook | cut -d' ' -f1 > build/keys_hook.txt; ls -l build/loader.bin; cat build/keys_hook.txt
