/* The launcher runs from the last 10 KB of the 460,800-byte app buffer */
SECTIONS { . = 0x9EE790A0; .text : { *(.text.start) *(.text*) *(.rodata*) *(.data*) *(.bss*) *(COMMON) . = ALIGN(4); __end = .; } ASSERT(__end <= 0x9EE7B8A0, "too big") /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) } }
