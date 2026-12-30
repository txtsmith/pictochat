// flags: -O4,p -noThumb
#include "include/wl_work_arm7.h"

extern unsigned int WlParam_SetNullKeyResMode(unsigned int);

int WlParam_HandleSetNullKeyResMode(u8 *a0, u8 *a1)
{
    int t1, v7;
    *(s16 *)(a1 + 0x2) = 1;
    t1 = WL_WORK->mac.state;
    if ((u32)t1 >= (u32)16) {
        v7 = WlParam_SetNullKeyResMode(*(u16 *)(a0 + 0x10));
    } else {
        v7 = 1;
    }
    return v7;
}
