// flags: -O4,p -noThumb
#include "include/wl_work_arm7.h"

void WlTx_StartBeacon(void)
{
    u8 *t2;
    t2 = (u8 *)WL_WORK + 0x4a4;
    *(s16 *)t2 = 1;
    (*(s16 *)0x04808080) = ((u32)((*(int *)(t2 + 0x8)) & 0x3fff) >> 1) | 0x8000;
}
