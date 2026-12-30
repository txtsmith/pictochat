// flags: -O4,p -noThumb
#include "include/nds/types.h"

asm void RTCi_GpioSendCommand(void)
{
        mov     ip, #0x4000000
        add     ip, ip, #0x138
        orr     r1, r0, r1
        ldrh    r0, [ip]
        bic     r0, r0, #0x77
        orr     r0, r0, #0x74
        mov     r2, #0
@L1c:
        bic     r0, r0, #3
        orr     r0, r0, #0
        mov     r3, #1
        tst     r3, r1, lsr r2
        movne   r3, #1
        moveq   r3, #0
        orr     r0, r0, r3
        strh    r0, [ip]
        mov     r3, #9
@L40:
        subs    r3, r3, #1
        bne     @L40
        bic     r0, r0, #2
        orr     r0, r0, #2
        strh    r0, [ip]
        mov     r3, #9
@L58:
        subs    r3, r3, #1
        bne     @L58
        add     r2, r2, #1
        cmp     r2, #8
        bne     @L1c
        bx      lr
}
