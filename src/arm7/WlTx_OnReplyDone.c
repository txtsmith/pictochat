// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"

void WlTx_OnReplyDone(int a0)
{
    u8 t1;
    u8 *t2;
    t1 = *(u16 *)(*(int *)(a0 + 0x8) + 0x4);
    t2 = (u8 *)(int)WL_WORK;
    if (((u8)t1) == 0) {
        *(int *)(t2 + 0x5a8) = (*(int *)(t2 + 0x5a8)) + 1;
    } else {
        *(int *)(t2 + 0x5a4) = (*(int *)(t2 + 0x5a4)) + ((u8)t1);
    }
    *(s16 *)(a0 + 0x4) = (*(u16 *)(a0 + 0x4)) + 1;
    *(s16 *)a0 = 0;
}
