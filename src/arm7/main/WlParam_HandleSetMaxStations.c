// flags: -O4,p -noThumb
#include "include/wl_work_arm7.h"

int WlParam_HandleSetMaxStations(u8 *a0, u8 *a1)
{
    WlWork *t3;
    int t4, v6;
    *(s16 *)(a1 + 0x2) = 1;
    if ((u32)(WL_WORK->mac.state) > (u32)32) {
        return 1;
    }
    *(s16 *)(a0 + 0x10) = (*(u16 *)(a0 + 0x10)) + 1;
    t3 = WL_WORK;
    t4 = *(u16 *)(a0 + 0x10);
    if ((u32)t4 > (u32)(*(u16 *)((u8 *)t3 + 0x320))) {
        v6 = 5;
    } else {
        t3->cfg.stationCount = t4;
        v6 = 0;
    }
    return v6;
}
