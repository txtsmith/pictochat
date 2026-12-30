// flags: -O4,p -noThumb
#include "include/nitro/os/protectionRegion.h"

// The enable bit of the CP15 control register. Both return its new value.

asm unsigned int OS_EnableProtectionUnit(void)
{
    mrc     p15, 0, r0, c1, c0, 0
    orr     r0, r0, #1
    mcr     p15, 0, r0, c1, c0, 0
    bx      lr
}

asm unsigned int OS_DisableProtectionUnit(void)
{
    mrc     p15, 0, r0, c1, c0, 0
    bic     r0, r0, #1
    mcr     p15, 0, r0, c1, c0, 0
    bx      lr
}
