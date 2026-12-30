// flags: -O4,s -noThumb
#include "include/nitro/os/system.h"

// Dispatches on the 7-bit sub-command packed into bits 8..14 of the second
// word.  Sub-command 0x10 is handled locally by raising the flag at
// 0x03804f60; everything else is forwarded to OS_Terminate.  The tag
// and the error flag are unused.
// NOTE: verify with --size 0x34, not funcs.json's 0x30 - the stated size
// excludes this function's own trailing pool word.

extern unsigned short G_03804f60;

void OSi_CommonCallback(PXIFifoTag tag, u32 data, BOOL err) {
    unsigned short cmd = (unsigned short)((data & 0x7f00) >> 8);

    if (cmd == 0x10) {
        G_03804f60 = 1;
    } else {
        OS_Terminate();
    }
}
