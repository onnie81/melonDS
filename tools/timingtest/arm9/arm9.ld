ENTRY(_start)

MEMORY
{
    ram : ORIGIN = 0x02000000, LENGTH = 0x00100000
}

SECTIONS
{
    .text : { *(.text.start) *(.text .text.*) *(.rodata .rodata.*) } > ram
    .data : { *(.data .data.*) . = ALIGN(4); } > ram
    .bss (NOLOAD) : { __bss_start = .; *(.bss .bss.*) *(COMMON) . = ALIGN(4); __bss_end = .; } > ram
    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.attributes) *(.comment) }
}
