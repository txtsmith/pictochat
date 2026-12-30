// flags: -O4,p -noThumb
#include "include/wl_work_arm7.h"

int WlParam_HandleGetEnableChannel(int a0, u8 *a1)
{
    *(s16 *)(a1 + 0x2) = 3;
    *(u16 *)(a1 + 0x6) = WL_WORK->cfg.enableChannel;
    *(u16 *)(a1 + 0x8) = WL_WORK->mac.channel;
    return 0;
}
