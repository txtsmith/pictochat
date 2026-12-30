// flags: -O4,s -noThumb
#include "include/os_wram_arm7.h"

// Same shape as OS_SetIrqMask but for REG_IF (0x04000214): atomically replaces
// it and returns the previous value, with interrupts held off by the
// OSi_DisableIrq / inlined-swap-back pair.
// NOTE: verify with --size 0x34, not funcs.json's 0x30 - the stated size
// excludes this function's own trailing pool word.


unsigned int OS_ResetRequestIrqMask(unsigned int value) {
    volatile unsigned int *irqflags = (volatile unsigned int *)0x04000214;
    volatile unsigned short *ime = (volatile unsigned short *)0x04000208;
    unsigned short saved = OSi_DisableIrq();
    unsigned int old = *irqflags;
    unsigned short dummy;

    *irqflags = value;
    dummy = *ime;
    *ime = saved;
    return old;
}
