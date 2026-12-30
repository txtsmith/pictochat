// flags: -O4,p -noThumb
#include "include/wl_work_arm7.h"

int WlDev_HandleGetState(int a0, u8 *a1)
{
    *(s16 *)(a1 + 0x2) = 2;
    *(u16 *)(a1 + 0x6) = WL_WORK->mac.state;
    return 0;
}
