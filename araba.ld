SECTIONS { . = 0; .all : { *(.head) *(.text*) *(.rodata*) *(.data*) *(.bss*) } /DISCARD/ : { *(.comment) *(.eh_frame*) *(.note*) } }
