SECTIONS { . = 0x9EE0B0B0; .text : { *(.text.start) *(.text*) *(.rodata*) *(.data*) *(.bss*) *(COMMON) . = ALIGN(4); } /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) } }
