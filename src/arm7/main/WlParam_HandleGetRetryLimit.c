// flags: -O4,p -noThumb
#include "include/wl_work_arm7.h"

int WlParam_HandleGetRetryLimit(int a0, u8 *a1)
{
    *(s16 *)(a1 + 0x2) = 2;
    *(u16 *)(a1 + 0x6) = *(u16 *)((u8 *)WL_WORK + 0x32a);
    return 0;
}
