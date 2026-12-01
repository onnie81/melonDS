    .syntax unified
    .section .text.start, "ax"
    .arm
    .global _start
_start:
    msr     cpsr_c, #0xDF
    mov     r0, #0x04000000
    str     r0, [r0, #0x208]
    ldr     sp, =0x0380FD00
    bl      main7
1:  b       1b
    .pool
