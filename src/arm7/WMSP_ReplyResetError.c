// flags: -noThumb
#include "include/os_wram_arm7.h"
#include "include/nitro/wm/wm_sp.h"

void WMSP_ReplyResetError(u16 a, u16 b)
{
    unsigned short *p = FUN_037d14bc();
    p[0] = 1;
    p[1] = 1;
    p[2] = a;
    p[3] = b;
    FUN_037d1464(p);
}
