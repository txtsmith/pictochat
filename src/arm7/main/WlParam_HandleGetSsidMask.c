// flags: -O4,p -noThumb
#include "include/wl_work_arm7.h"

int WlParam_HandleGetSsidMask(int a0, u8 *a1)
{
    int v2;
    u8 *v3, *v4;
    *(s16 *)(a1 + 0x2) = 17;
    v2 = 0;
    v3 = (u8 *)(((int)WL_WORK) + 0x384);
    v4 = a1 + 6;
    do {
        *(u16 *)v4 = *(u16 *)v3;
        v2 = v2 + 1;
        v3 = v3 + 2;
        v4 = v4 + 2;
    } while ((u32)v2 < (u32)16);
    return 0;
}
