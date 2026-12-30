// flags: -O4,p -noThumb
#include "include/nds/types.h"

asm void RTCi_GpioReceiveData(void)
{
        mov     ip, #0x4000000
        add     ip, ip, #0x138
@L8:
        stmdb   sp!, {r0, r1}
        ldrh    r0, [ip]
        bic     r0, r0, #0x77
        orr     r0, r0, #0x64
        mov     r2, #0
        mov     r1, #0
@L20:
        bic     r0, r0, #3
        orr     r0, r0, #0
        strh    r0, [ip]
        mov     r3, #9
@L30:
        subs    r3, r3, #1
        bne     @L30
        ldrh    r0, [ip]
        and     r3, r0, #1
        cmp     r3, #1
        moveq   r3, #0x80
        movne   r3, #0
        orr     r2, r3, r2, lsr #1
        bic     r0, r0, #2
        orr     r0, r0, #2
        strh    r0, [ip]
        mov     r3, #9
@L60:
        subs    r3, r3, #1
        bne     @L60
        add     r1, r1, #1
        cmp     r1, #8
        bne     @L20
        ldmia   sp!, {r0, r1}
        tst     r0, #1
        beq     @L98
        ldrh    r3, [r0, #-1]
        bic     r3, r3, #0xff00
        mov     r2, r2, lsl #8
        orr     r3, r2, r3
        strh    r3, [r0, #-1]
        b       @La8
@L98:
        ldrh    r3, [r0]
        bic     r3, r3, #0xff
        orr     r3, r3, r2
        strh    r3, [r0]
@La8:
        add     r0, r0, #1
        subs    r1, r1, #1
        bne     @L8
        bx      lr
}
