SECTIONS { . = 0x6800B9A0; .text : { *(.text.start) *(.text*) *(.rodata*) *(.data*) . = ALIGN(4); }
 __bss_start = .; .bss (NOLOAD) : { *(.bss*) *(COMMON) . = ALIGN(4); } __res_end = .; ASSERT(__res_end <= 0x6800FC00, "too big")
 /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) } }
