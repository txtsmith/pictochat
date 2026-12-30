// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"

extern void WlWork_ClearCounters(void);

int WlDev_HandleClearInfo(int a0, u8 *a1)
{
    int v3;
    if (WL_WORK->mac.state != 0) {
        *(s16 *)(a1 + 0x2) = 1;
        WlWork_ClearCounters();
        v3 = 0;
    } else {
        v3 = 1;
    }
    return v3;
}
