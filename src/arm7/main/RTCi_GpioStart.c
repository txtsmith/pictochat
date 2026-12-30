// flags: -O4,p -noThumb
#include "include/nds/types.h"

asm void RTCi_GpioStart(void)
{
        mov     ip, #0x4000000
        add     ip, ip, #0x138
        ldrh    r0, [ip]
        bic     r0, r0, #0x77
        orr     r0, r0, #0x72
        strh    r0, [ip]
        mov     r3, #2
@L1c:
        subs    r3, r3, #1
        bne     @L1c
        bic     r0, r0, #4
        orr     r0, r0, #4
        strh    r0, [ip]
        mov     r3, #2
@L34:
        subs    r3, r3, #1
        bne     @L34
        bx      lr
}
