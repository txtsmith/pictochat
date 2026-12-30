// flags: -O4,p -noThumb
#include "include/os_wram_arm7.h"
#include "include/wl_work_arm7.h"

extern void WlTx_StartQueue(int);
extern void WlWork_AddStationRef(unsigned short *);

int WlMa_HandleTestData(u8 *a0, u8 *a1)
{
    int t0;
    WlWork *t2;
    *(s16 *)(a1 + 0x2) = 1;
    *(u16 *)(a0 + 0xc) = 0xffff;
    *(s16 *)(a0 + 0x12) = 0;
    t0 = *(u16 *)(a0 + 0x16);
    *(u16 *)(a0 + 0x22) = t0;
    WlWork_AddStationRef((unsigned short *)(a0 + 16));
    t2 = WL_WORK;
    FUN_037c5a18((void *)(((u8 *)t2) + 0x200), (void *)(((u8 *)t2) + 0x194), (int)a0);
    WlTx_StartQueue(0);
    return 0;
}
