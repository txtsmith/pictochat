// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

extern int WlMem_IsSameMac(void *a, void *b);

BOOL WlTx_IsMgmtQueued(void *mac, int type)
{
    BufNode *node = WL_WORK->buf.txList[1].head;

    while (node != (BufNode *)-1) {
        if (*(u16 *)((u8 *)node + 0x24) == type && WlMem_IsSameMac((u8 *)node + 0x28, mac)) {
            return TRUE;
        }
        node = FUN_037c5b10(node);
    }
    return FALSE;
}
