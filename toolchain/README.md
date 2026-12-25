# Toolchain

GNU binutils 2.42 and GCC 14.2.0 for `fr30-elf`, with one patch. The binaries of this repository were built with it.

```
tar xf binutils-2.42.tar.xz; tar xf gcc-14.2.0.tar.xz
(cd gcc-14.2.0 && patch -p1 < /path/to/toolchain/gcc-14.2.0-fr30.patch)
mkdir bb bg
(cd bb && ../binutils-2.42/configure --target=fr30-elf --prefix=$PREFIX --disable-nls --disable-werror --disable-gdb && make && make install)
export PATH=$PREFIX/bin:$PATH
(cd bg && ../gcc-14.2.0/configure --target=fr30-elf --prefix=$PREFIX --enable-languages=c --disable-nls --disable-libssp \
   --without-headers --disable-shared --disable-threads && make all-gcc && make install-gcc)
```

GCC also needs GMP, MPFR and MPC installed.

## Why the patch: bugs in GCC for FR30

1. **Loading some constants destroys the result of a comparison.** Constants such as `0xFF000000` are made with a shift, which changes the
   flags. GCC can put it between a comparison and its branch, or drop the comparison. The patch disables those two rules.
2. **Delay slots:** a comparison can be moved and then overwritten by another. All the builds use `-fno-delayed-branch`.
3. Adding a large offset to a pointer held in the same register can be wrong (also seen on the D600). The builds stop if they see it.
4. **Linker:** `call symbol` between assembly files, with a 12-bit distance, is calculated wrong. Use `ldi:32 #symbol,r12` and `call @r12`.

`sdk/check_flags.py` looks for the first two in the compiled code, and all the builds run it.
