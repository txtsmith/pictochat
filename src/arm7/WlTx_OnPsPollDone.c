// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"

void WlTx_OnPsPollDone(u8 *a0)
{
    WlWork *t1;
    t1 = WL_WORK;
    *(int *)((u8 *)t1 + 0x544) = (*(int *)((u8 *)t1 + 0x544)) + ((u8)(*(u16 *)(a0 + 0x4)));
    if (((*(u16 *)a0) & 2) != 0) {
        t1->txErrorCount = t1->txErrorCount + 1;
    } else {
        t1->txOkCount = t1->txOkCount + 1;
        t1->txUnicastCount = t1->txUnicastCount + 1;
    }
    *(s16 *)((u8 *)WL_WORK + 0x454) = 0;
}
