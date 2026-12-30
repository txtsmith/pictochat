// flags: -O4,p -noThumb
#include "include/nitro/mi/memory.h"

// HAND-ASM: fills size bytes at dest with a 16-bit value.

asm void MIi_CpuClear16(u16 data, void *destp, u32 size)
{
        mov     r3, #0
@loop:
        cmp     r3, r2
        strlth  r0, [r1, r3]
        addlt   r3, r3, #2
        blt     @loop
        bx      lr
}

// HAND-ASM: copies size bytes in 16-bit units.

asm void MIi_CpuCopy16(const void *srcp, void *destp, u32 size)
{
        mov     ip, #0
@loop:
        cmp     ip, r2
        ldrlth  r3, [r0, ip]
        strlth  r3, [r1, ip]
        addlt   ip, ip, #2
        blt     @loop
        bx      lr
}

// Cross-matched from sm64ds-decomp (https://github.com/tangosdev/sm64ds-decomp),
// src/MIi_CpuClear32.c (named MIi_CpuClear32 there). Compiles byte-identical here too (verified: tools/match.py
// --func MIi_CpuClear32 --addr 0x022c6fc8 --size 0x14 --module arm7
// --version dsi/1.3) - this is a compiler-runtime/SDK primitive (MSL or
// NitroSDK/TwlSDK hardware abstraction layer) statically linked unchanged
// across both projects, not game-specific code. See notes/cross-project-matching.md.
// HAND-ASM PRIMITIVE: byte-faithful asm-block match. This function was assembly
// in the original (SDK/runtime primitive: block copy, matrix/math, CP15, context
// switch, etc.), so there is no C to decompile it to -- the asm block is the
// faithful source. Counts as matched (asm-primitive policy), not a C transcription.

asm void MIi_CpuClear32(u32 data, void *destp, u32 size) {
    add ip, r1, r2
loop:
    cmp r1, ip
    stmltia r1!, {r0}
    blt loop
    bx lr
}

// HAND-ASM: copies size bytes in 32-bit units.

asm void MIi_CpuCopy32(const void *src, void *dest, unsigned int size)
{
        add     ip, r1, r2
@loop:
        cmp     r1, ip
        ldmltia r0!, {r2}
        stmltia r1!, {r2}
        blt     @loop
        bx      lr
}

// HAND-ASM: fills size bytes at dest with a word, 32 bytes per pass then by words.

asm void MIi_CpuClearFast(unsigned int data, void *dest, unsigned int size)
{
        stmfd   sp!, {r4-r9}
        add     r9, r1, r2
        mov     ip, r2, lsr #5
        add     ip, r1, ip, lsl #5
        mov     r2, r0
        mov     r3, r2
        mov     r4, r2
        mov     r5, r2
        mov     r6, r2
        mov     r7, r2
        mov     r8, r2
@loop32:
        cmp     r1, ip
        stmltia r1!, {r0, r2-r8}
        blt     @loop32
@loop4:
        cmp     r1, r9
        stmltia r1!, {r0}
        blt     @loop4
        ldmfd   sp!, {r4-r9}
        bx      lr
}

// HAND-ASM PRIMITIVE: NitroSDK byte fill (dest, data, size) built from
// halfword and word stores; the alignment prologue with several mid-function
// bx lr exits is the SDK's assembly, not compiler output.
asm void MI_CpuFill8(void *dest, u8 data, u32 size)
{
    cmp r2, #0
    bxeq lr
    tst r0, #1
    beq @L1
    ldrh ip, [r0, #-1]
    and ip, ip, #0xff
    orr r3, ip, r1, lsl #8
    strh r3, [r0, #-1]
    add r0, r0, #1
    subs r2, r2, #1
    bxeq lr
@L1:
    cmp r2, #2
    blo @L5
    orr r1, r1, r1, lsl #8
    tst r0, #2
    beq @L2
    strh r1, [r0], #2
    subs r2, r2, #2
    bxeq lr
@L2:
    orr r1, r1, r1, lsl #16
    bics r3, r2, #3
    beq @L4
    sub r2, r2, r3
    add ip, r3, r0
@L3:
    str r1, [r0], #4
    cmp r0, ip
    blo @L3
@L4:
    tst r2, #2
    strneh r1, [r0], #2
@L5:
    tst r2, #1
    bxeq lr
    ldrh r3, [r0]
    and r3, r3, #0xff00
    and r1, r1, #0xff
    orr r1, r1, r3
    strh r1, [r0]
    bx lr
}

// HAND-ASM PRIMITIVE: NitroSDK byte copy (src, dest, size) built from
// halfword and word moves, with a byte-shifting path for mismatched
// alignment and several mid-function bx lr exits (the SDK's assembly).
asm void MI_CpuCopy8(const void *src, void *dest, u32 size)
{
    cmp r2, #0
    bxeq lr
    tst r1, #1
    beq @L6
    ldrh ip, [r1, #-1]
    and ip, ip, #0xff
    tst r0, #1
    ldrneh r3, [r0, #-1]
    movne r3, r3, lsr #8
    ldreqh r3, [r0]
    orr r3, ip, r3, lsl #8
    strh r3, [r1, #-1]
    add r0, r0, #1
    add r1, r1, #1
    subs r2, r2, #1
    bxeq lr
@L6:
    eor ip, r1, r0
    tst ip, #1
    beq @L9
    bic r0, r0, #1
    ldrh ip, [r0], #2
    mov r3, ip, lsr #8
    subs r2, r2, #2
    blo @L8
@L7:
    ldrh ip, [r0], #2
    orr ip, r3, ip, lsl #8
    strh ip, [r1], #2
    mov r3, ip, lsr #0x10
    subs r2, r2, #2
    bhs @L7
@L8:
    tst r2, #1
    bxeq lr
    ldrh ip, [r1]
    and ip, ip, #0xff00
    orr ip, ip, r3
    strh ip, [r1]
    bx lr
@L9:
    tst ip, #2
    beq @L11
    bics r3, r2, #1
    beq @L15
    sub r2, r2, r3
    add ip, r3, r1
@L10:
    ldrh r3, [r0], #2
    strh r3, [r1], #2
    cmp r1, ip
    blo @L10
    b @L15
@L11:
    cmp r2, #2
    blo @L15
    tst r1, #2
    beq @L12
    ldrh r3, [r0], #2
    strh r3, [r1], #2
    subs r2, r2, #2
    bxeq lr
@L12:
    bics r3, r2, #3
    beq @L14
    sub r2, r2, r3
    add ip, r3, r1
@L13:
    ldr r3, [r0], #4
    str r3, [r1], #4
    cmp r1, ip
    blo @L13
@L14:
    tst r2, #2
    ldrneh r3, [r0], #2
    strneh r3, [r1], #2
@L15:
    tst r2, #1
    bxeq lr
    ldrh r2, [r1]
    ldrh r0, [r0]
    and r2, r2, #0xff00
    and r0, r0, #0xff
    orr r0, r2, r0
    strh r0, [r1]
    bx lr
}
