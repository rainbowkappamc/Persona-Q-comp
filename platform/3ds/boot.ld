ENTRY(_start)
SECTIONS {
 . = 0x00100000;
 .text : { KEEP(*(.text._start)) *(.text*) }
 . = ALIGN(0x1000);
 .rodata : { *(.rodata*) }
 .ARM.exidx : { *(.ARM.exidx*) }
 . = ALIGN(0x1000);
 .data : { *(.data*) }
 .bss (NOLOAD) : { *(.bss*) *(COMMON) }
 /DISCARD/ : { *(.comment) *(.ARM.attributes) }
}
