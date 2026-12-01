@ ARM7 multiply loops (executed from WRAM). r0 = iterations (> 0), r1 = multiplier

    .syntax unified
    .section .text.kernels, "ax"
    .arm

    .macro KERNEL name
    .balign 4
    .global \name
\name:
    .endm

    .macro X8 insn:vararg
    \insn
    \insn
    \insn
    \insn
    \insn
    \insn
    \insn
    \insn
    .endm

KERNEL k7_nop8
1:  X8 mov r0, r0
    subs    r0, r0, #1
    bne     1b
    bx      lr

KERNEL k7_mul
    ldr     r2, =0x5A5A5A5A
1:  X8 mul r3, r2, r1
    subs    r0, r0, #1
    bne     1b
    bx      lr

KERNEL k7_mla
    ldr     r2, =0x5A5A5A5A
    mov     r3, #0
1:  X8 mla r3, r2, r1, r3
    subs    r0, r0, #1
    bne     1b
    bx      lr

KERNEL k7_umull
    ldr     r2, =0x5A5A5A5A
1:  X8 umull r3, r12, r2, r1
    subs    r0, r0, #1
    bne     1b
    bx      lr

KERNEL k7_smull
    ldr     r2, =0x5A5A5A5A
1:  X8 smull r3, r12, r2, r1
    subs    r0, r0, #1
    bne     1b
    bx      lr

    .pool

KERNEL k7_tnop8
    adr     r12, 10f
    add     r12, r12, #1
    bx      r12
    .thumb
    .balign 4
10: X8 mov r8, r8
    subs    r0, #1
    bne     10b
    bx      lr
    .arm

@ Thumb MUL uses Rd as the multiplier, so keep r2 = 1 to leave r3 unchanged across the loop
KERNEL k7_tmul
    adr     r12, 10f
    add     r12, r12, #1
    bx      r12
    .thumb
    .balign 4
10: movs    r3, r1
    movs    r2, #1
11: X8 muls r3, r2, r3
    subs    r0, #1
    bne     11b
    bx      lr
    .arm
