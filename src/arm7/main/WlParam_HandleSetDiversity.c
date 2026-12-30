// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"

extern int WlParam_SetDiversity(unsigned int, unsigned int);

int WlParam_HandleSetDiversity(u8 *a0, u8 *a1)
{
    int v8;
    *(s16 *)(a1 + 0x2) = 1;
    if ((u32)(WL_WORK->mac.state) >= (u32)16) {
        v8 = WlParam_SetDiversity(*(u16 *)(a0 + 0x10), *(u16 *)(a0 + 0x12));
    } else {
        v8 = 1;
    }
    return v8;
}
