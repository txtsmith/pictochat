// flags: -O4,p -noThumb
#include "include/wl_work_arm7.h"

void WlTx_StopBeacon(void)
{
    WlWork *t0;
    t0 = WL_WORK;
    (*(s16 *)0x04808080) = 0;
    *(s16 *)((u8 *)t0 + 0x4a4) = 0;
}
