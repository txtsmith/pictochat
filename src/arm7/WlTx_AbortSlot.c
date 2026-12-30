// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"

#pragma optimize_for_size reset

void WlTx_AbortSlot(int slot)
{
    WlTxSlot *s = &WL_WORK->tx.slot[slot];
    u16 status;

    if (s->active) {
        status = s->macFrame->status;
        if (status) {
            ((u16 *)s->frame)[4] = status;
        } else {
            ((u16 *)s->frame)[4] = 2;
        }
        s->done(s->frame, 0);
    }
}
