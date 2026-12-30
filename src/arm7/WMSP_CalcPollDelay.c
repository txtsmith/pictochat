// flags: -O4,p -noThumb
#include "include/nds/types.h"
#include "include/nitro/wm/wm_sp.h"

extern int FUN_022d5310(int a);

#define REG_VCOUNT (*(volatile u16 *)0x04000006)

u16 WMSP_CalcPollDelay(int a0, int a1, int a2, u16 a3)
{
    int lines;
    u32 now;
    u32 need;

    if (a1 & 0x8000) {
        a1 = a1 & 0x7fff;
    } else {
        a1 = (a1 + 28) * 4 + 102;
    }
    need = ((a0 + 34) * 4 + 96) + (a1 * FUN_022d5310(a2) + 0x388);
    now = REG_VCOUNT;
    lines = a3 - 2 - now;
    for (; lines < 0; lines += 0x107) {
    }
    lines *= 127;
    lines = lines / 20;
    if (lines * 10 < need) {
        lines = 0;
    }
    return lines;
}
