    .syntax unified
    .section .text.start, "ax"
    .arm
    .global _start
_start:
    msr     cpsr_c, #0xDF
    mov     r0, #0x04000000
    str     r0, [r0, #0x208]

    @ turn off MPU, caches and TCMs before setting them up
    ldr     r0, =0x00002078
    mcr     p15, 0, r0, c1, c0, 0
    mov     r0, #0
    mcr     p15, 0, r0, c7, c5, 0
    mcr     p15, 0, r0, c7, c6, 0
    mcr     p15, 0, r0, c7, c10, 4

    @ ITCM at 0x0 (32MB mirror), DTCM at 0x0B000000 (16KB)
    mov     r0, #0x20
    mcr     p15, 0, r0, c9, c1, 1
    ldr     r0, =0x0B00000A
    mcr     p15, 0, r0, c9, c1, 0

    @ region 0: full 4GB background
    @ region 1: 4MB main RAM (I-cache enabled)
    @ region 2: 0x02300000 1MB (uncached)
    ldr     r0, =0x0000003F
    mcr     p15, 0, r0, c6, c0, 0
    ldr     r0, =0x0200002B
    mcr     p15, 0, r0, c6, c1, 0
    ldr     r0, =0x02300027
    mcr     p15, 0, r0, c6, c2, 0
    mov     r0, #0
    mcr     p15, 0, r0, c6, c3, 0
    mcr     p15, 0, r0, c6, c4, 0
    mcr     p15, 0, r0, c6, c5, 0
    mcr     p15, 0, r0, c6, c6, 0
    mcr     p15, 0, r0, c6, c7, 0
    mcr     p15, 0, r0, c2, c0, 0
    mcr     p15, 0, r0, c3, c0, 0
    mov     r0, #2
    mcr     p15, 0, r0, c2, c0, 1
    ldr     r0, =0x333
    mcr     p15, 0, r0, c5, c0, 2
    mcr     p15, 0, r0, c5, c0, 3

    @ enable MPU, I-cache, DTCM and ITCM (keep D-cache and write buffer off)
    ldr     r0, =0x00053079
    mcr     p15, 0, r0, c1, c0, 0

    ldr     sp, =0x0B003F00

    ldr     r0, =__bss_start
    ldr     r1, =__bss_end
    mov     r2, #0
1:  cmp     r0, r1
    strlo   r2, [r0], #4
    blo     1b

    bl      main
2:  b       2b

    .global icache_invalidate
icache_invalidate:
    mov     r0, #0
    mcr     p15, 0, r0, c7, c5, 0
    bx      lr

    .pool
