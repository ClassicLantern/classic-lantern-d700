SECTIONS { . = 0x005D0000; .text : { *(.text.start) *(.text*) *(.rodata*) *(.data*) *(.bss*) *(COMMON) . = ALIGN(4); } /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) } }
