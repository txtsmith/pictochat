// flags: -O4,s -noThumb
#include "include/os_wram_arm7.h"
#include "include/wl_work_arm7.h"

extern int WlWork_CheckConfigCrc(unsigned int *);

int WlDev_HandleIdle(int a0, u8 *a1)
{
    int v7, v6;
    *(s16 *)(a1 + 0x2) = 1;
    v7 = 1;
    if ((u32)(WL_WORK->mac.state) <= (u32)32 && WL_WORK->mac.unk_12 == 0) {
        if ((WlWork_CheckConfigCrc((unsigned int *)0)) != 0) {
            v6 = 14;
        } else {
            FUN_037c62c0(16);
            v6 = 0;
        }
        v7 = v6;
    }
    return v7;
}
