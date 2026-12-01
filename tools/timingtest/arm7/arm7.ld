ENTRY(_start)

MEMORY
{
    wram : ORIGIN = 0x037F8000, LENGTH = 0x00008000
}

SECTIONS
{
    .text : { *(.text.start) *(.text .text.*) *(.rodata .rodata.*) *(.data .data.*) . = ALIGN(4); } > wram
    .bss (NOLOAD) : { *(.bss .bss.*) *(COMMON) } > wram
    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.attributes) *(.comment) }
}
