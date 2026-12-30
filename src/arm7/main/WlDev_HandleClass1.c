// flags: -O4,s -noThumb
#include "include/os_wram_arm7.h"
#include "include/wl_work_arm7.h"

int WlDev_HandleClass1(int a0, u8 *a1)
{
    int v4;
    *(s16 *)(a1 + 0x2) = 1;
    if (WL_WORK->mac.state == 16 || (WL_WORK->mac.state == 32 && WL_WORK->mac.unk_12 == 0)) {
        FUN_037c62c0(32);
        v4 = 0;
    } else {
        v4 = 1;
    }
    return v4;
}
