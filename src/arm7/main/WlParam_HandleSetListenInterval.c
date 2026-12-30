// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"

extern int WlParam_SetListenInterval(unsigned short);

int WlParam_HandleSetListenInterval(u8 *a0, u8 *a1)
{
    int v4;
    *(s16 *)(a1 + 0x2) = 1;
    if (WL_WORK->cfg.mode != 2 && WL_WORK->cfg.mode != 3) {
        v4 = 11;
    } else {
        v4 = WlParam_SetListenInterval(*(u16 *)(a0 + 0x10));
    }
    return v4;
}
