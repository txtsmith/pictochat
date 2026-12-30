// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"

extern int WlParam_SetBeaconPeriod(unsigned short);

int WlParam_HandleSetBeaconPeriod(u8 *a0, u8 *a1)
{
    int v4;
    *(s16 *)(a1 + 0x2) = 1;
    if (WL_WORK->cfg.mode != 1) {
        v4 = 11;
    } else {
        v4 = WlParam_SetBeaconPeriod(*(u16 *)(a0 + 0x10));
    }
    return v4;
}
