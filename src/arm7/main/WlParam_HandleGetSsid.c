// flags: -O4,p -noThumb
#include "include/wl_work_arm7.h"

int WlParam_HandleGetSsid(int a0, u8 *a1)
{
    int v5;
    WlWork *t2;
    u8 *v4, *v6;
    *(s16 *)(a1 + 0x2) = 18;
    *(s16 *)(a1 + 0x6) = WL_WORK->mac.ssidLength;
    t2 = WL_WORK;
    v4 = (u8 *)(((u8 *)t2) + 0x364);
    v5 = 0;
    v6 = a1 + 8;
    do {
        *(u16 *)v6 = *(u16 *)v4;
        v4 = v4 + 2;
        v5 = v5 + 2;
        v6 = v6 + 2;
    } while ((u32)v5 < (u32)32);
    return 0;
}
