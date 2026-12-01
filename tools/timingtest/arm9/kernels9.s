@ ARM9 timing loops. Must stay position-independent since main.c copies this block
@ into ITCM, cached main RAM, and uncached main RAM.
@ r0 = iteration count (> 0), r1 = scratch buffer (DTCM for branch tests, uncached RAM for the rest; prefilled with 1s)

    .syntax unified
    .section .text.kernels, "ax"
    .arm

    .balign 32
    .global k9_begin
k9_begin:

    .macro KERNEL name
    .balign 32
    .global \name
\name:
    .endm

    .macro THUMB_ENTRY label
    adr     r2, \label
    add     r2, r2, #1
    bx      r2
    .endm

KERNEL k9_b
1:  subs    r0, r0, #1
    beq     2f
    b       1b
2:  bx      lr

KERNEL k9_bx
    adr     r2, 1f
1:  subs    r0, r0, #1
    beq     2f
    bx      r2
2:  bx      lr

KERNEL k9_blx
    mov     r3, lr
    adr     r2, 1f
1:  subs    r0, r0, #1
    beq     2f
    blx     r2
2:  bx      r3

KERNEL k9_movpc
    adr     r2, 1f
1:  subs    r0, r0, #1
    beq     2f
    mov     pc, r2
2:  bx      lr

KERNEL k9_ldrpc
    adr     r2, 1f
    str     r2, [r1, #64]
1:  subs    r0, r0, #1
    beq     2f
    ldr     pc, [r1, #64]
2:  bx      lr

KERNEL k9_ldmpc
    adr     r2, 1f
    add     r12, r1, #64
    str     r2, [r12]
1:  subs    r0, r0, #1
    beq     2f
    ldm     r12, {pc}
2:  bx      lr

KERNEL k9_tbx_al
    THUMB_ENTRY 10f
    .thumb
    .balign 4
10: subs    r0, #1
    beq     20f
    bx      r2
20: bx      lr
    .arm

KERNEL k9_tbx_un
    THUMB_ENTRY 10f
    .thumb
    .balign 4
    nop
10: subs    r0, #1
    beq     20f
    bx      r2
20: bx      lr
    .arm

KERNEL k9_tbne
    THUMB_ENTRY 10f
    .thumb
    .balign 4
10: subs    r0, #1
    bne     10b
    bx      lr
    .arm

KERNEL k9_tbeq
    THUMB_ENTRY 10f
    .thumb
    .balign 4
10: subs    r0, #1
    beq     20f
    b       10b
20: bx      lr
    .arm

KERNEL k9_nop4
    push    {r4, r5}
    movs    r0, r0
1:  mov     r0, r0
    mov     r0, r0
    mov     r0, r0
    mov     r0, r0
    subs    r0, r0, #1
    bne     1b
    pop     {r4, r5}
    bx      lr

KERNEL k9_ldr4
    push    {r4, r5}
    movs    r0, r0
1:  ldr     r2, [r1]
    ldr     r3, [r1, #4]
    ldr     r4, [r1, #8]
    ldr     r5, [r1, #12]
    subs    r0, r0, #1
    bne     1b
    pop     {r4, r5}
    bx      lr

KERNEL k9_ldrne4
    push    {r4, r5}
    movs    r0, r0
1:  ldrne   r2, [r1]
    ldrne   r3, [r1, #4]
    ldrne   r4, [r1, #8]
    ldrne   r5, [r1, #12]
    subs    r0, r0, #1
    bne     1b
    pop     {r4, r5}
    bx      lr

KERNEL k9_ldreq4
    push    {r4, r5}
    movs    r0, r0
1:  ldreq   r2, [r1]
    ldreq   r3, [r1, #4]
    ldreq   r4, [r1, #8]
    ldreq   r5, [r1, #12]
    subs    r0, r0, #1
    bne     1b
    pop     {r4, r5}
    bx      lr

KERNEL k9_str4
    push    {r4, r5}
    movs    r0, r0
1:  str     r2, [r1, #32]
    str     r3, [r1, #36]
    str     r4, [r1, #40]
    str     r5, [r1, #44]
    subs    r0, r0, #1
    bne     1b
    pop     {r4, r5}
    bx      lr

KERNEL k9_strne4
    push    {r4, r5}
    movs    r0, r0
1:  strne   r2, [r1, #32]
    strne   r3, [r1, #36]
    strne   r4, [r1, #40]
    strne   r5, [r1, #44]
    subs    r0, r0, #1
    bne     1b
    pop     {r4, r5}
    bx      lr

KERNEL k9_streq4
    push    {r4, r5}
    movs    r0, r0
1:  streq   r2, [r1, #32]
    streq   r3, [r1, #36]
    streq   r4, [r1, #40]
    streq   r5, [r1, #44]
    subs    r0, r0, #1
    bne     1b
    pop     {r4, r5}
    bx      lr

KERNEL k9_addne4
    push    {r4, r5}
    movs    r0, r0
1:  addne   r2, r2, #1
    addne   r3, r3, #1
    addne   r4, r4, #1
    addne   r5, r5, #1
    subs    r0, r0, #1
    bne     1b
    pop     {r4, r5}
    bx      lr

KERNEL k9_addeq4
    push    {r4, r5}
    movs    r0, r0
1:  addeq   r2, r2, #1
    addeq   r3, r3, #1
    addeq   r4, r4, #1
    addeq   r5, r5, #1
    subs    r0, r0, #1
    bne     1b
    pop     {r4, r5}
    bx      lr

KERNEL k9_mixed
    push    {r4, r5}
1:  ldr     r2, [r1]
    cmp     r2, #0
    strne   r2, [r1, #32]
    streq   r2, [r1, #36]
    ldrne   r3, [r1, #4]
    ldreq   r4, [r1, #8]
    subs    r0, r0, #1
    bne     1b
    pop     {r4, r5}
    bx      lr

    .balign 32
    .global k9_end
k9_end:
