// flags: -O4,s -noThumb
#include "include/os_wram_arm7.h"
#include "include/wl_work_arm7.h"

extern u8 G_023169a0[];
extern int WlHw_CalcBbConfigCrc(void);
extern unsigned short WlHw_ReadBb(unsigned short);

int WlDev_HandleGetVersion(int a0, u8 *a1)
{
    *(s16 *)(a1 + 0x2) = 9;
    FUN_037cb78c(G_023169a0, a1 + 6, 8);
    *(u16 *)(a1 + 0xe) = *(volatile u16 *)0x04808000;
    if (((WL_WORK->features) & 0x8000) == 0) {
        *(s16 *)(a1 + 0x10) = 109;
        *(u16 *)(a1 + 0x12) = 0x933d;
    } else {
        *(s16 *)(a1 + 0x10) = WlHw_ReadBb(0);
        *(s16 *)(a1 + 0x12) = WlHw_CalcBbConfigCrc();
    }
    if (((WL_WORK->features) & 0x4000) != 0) {
        *(u16 *)(a1 + 0x14) = *(u16 *)((u8 *)WL_WORK + 0x5f8);
    } else {
        *(s16 *)(a1 + 0x14) = 2;
    }
    return 0;
}
