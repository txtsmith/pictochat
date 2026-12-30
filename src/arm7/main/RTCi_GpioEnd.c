// flags: -O4,p -noThumb
#include "include/nds/types.h"

asm void RTCi_GpioEnd(void)
{
        mov     ip, #0x4000000
        add     ip, ip, #0x138
        mov     r3, #2
@Lc:
        subs    r3, r3, #1
        bne     @Lc
        ldrh    r0, [ip]
        bic     r0, r0, #4
        orr     r0, r0, #0
        strh    r0, [ip]
        mov     r3, #2
@L28:
        subs    r3, r3, #1
        bne     @L28
        bx      lr
}
