// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

extern void WlTx_FlushList(u32 q, int unlink);

#define W_TXBUF_RESET (*(volatile u16 *)0x048080b4)

extern void WlTx_AbortSlot(int slot);

void WlTx_AbortData(void)
{
    WlTxState *tx = &WL_WORK->tx;
    u32 irq = FUN_037c9084(0x01000000);

    if (WL_WORK->mac.mode == 1) {
        W_TXBUF_RESET = 9;
        if (tx->slot[2].active) {
            WlTx_AbortSlot(2);
        }
        WlTx_FlushList(2, 1);
    } else {
        W_TXBUF_RESET = 1;
    }
    if (tx->slot[0].active) {
        WlTx_AbortSlot(0);
    }
    WlTx_FlushList(0, 1);
    FUN_037c904c(irq);
}
