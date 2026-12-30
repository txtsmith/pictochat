// flags: -O4,s
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

#pragma thumb off
#pragma optimization_level 3

extern u16 WlWork_GetStationState(int idx);
extern u16 WlWork_GetStationFlag(int idx);
extern void WlHw_SetPowerState(int a);
extern void WlWork_ReleaseStationRef(void *frame);
extern void WlTx_ConfirmData(BufList *list, void *node);
extern int WlRx_IsWithinLifeTime(void *frame);
extern u16 WlWork_GetStationRefCount(u32 aid);
extern void WlTx_CopyFrameToMac(void *mac, void *node);

typedef struct WlTxFrame {
    u16 reason; u16 aid; u8 unk_04[4]; u16 result; u16 unk_0a; u16 rate; u16 pad; u16 unk_10; u16 bodyLen;
    u16 frameCtrl; u16 duration; u16 addr1[3]; u16 addr2[3]; u16 addr3[3]; u16 seq; u16 body[8];
} WlTxFrame;

void WlTx_StartQueue(int q)
{
    u32 a;
    volatile u16 *reg;
    WlMacState *mac;
    WlTxHeader *h;
    WlTxState *tx;
    WlTxSlot *slot;
    BufNode *cur;
    BufNode *next;
    WlTxFrame *frame;
    BufList *list;
    u16 aid;
    u32 irq;
    u32 fc;
    BufNode *node;
    mac = &WL_WORK->mac;
    tx = &WL_WORK->tx;
    slot = &tx->slot[q];
    list = &WL_WORK->buf.txList[q];
    if (list->count == 0) {
        return;
    }
    irq = FUN_037c9084(0x01000000);
    if (slot->active) {
        FUN_037c904c(irq);
        return;
    }
    next = list->head;
    for (;;) {
        if (next == (BufNode *)-1) {
            FUN_037c904c(irq);
            return;
        }
        cur = next;
        next = FUN_037c5b10(next);
        frame = (WlTxFrame *)((u8 *)cur + 0x10);
        aid = frame->aid;
        if (WlRx_IsWithinLifeTime(frame)) {
            tx->requeueCount++;
            frame->result = 2;
            slot->doneCount++;
            slot->done((struct WlTxFrame *)frame, 0);
            continue;
        }
        if (q == 0 || (q == 1 && WlWork_GetStationState(aid) == 0x40)) {
            if (!WlWork_GetStationFlag(aid)) {
                continue;
            }
            if (WlWork_GetStationState(aid) != 0x40) {
                frame->result = 2;
                WlTx_ConfirmData(list, (u8 *)frame - 0x10);
                WlWork_ReleaseStationRef(frame);
                continue;
            }
        }
        break;
    }
    slot->active = 1;
    slot->pad_02++;
    slot->frame = (struct WlTxFrame *)frame;
    h = slot->macFrame;
    if (mac->unk_10 == 0) {
        WlHw_SetPowerState(2);
    }
    WlTx_CopyFrameToMac(h, cur);
    if (mac->mode == 1 && WlWork_GetStationRefCount(aid) > 1) {
        h->frameCtrl |= 0x2000;
    }
    fc = frame->frameCtrl;
    reg = (volatile u16 *)0x048080a0 + q * 2;
    a = ((u32)h & 0x3fff) >> 1;
    if ((fc & 0xc) == 4) {
        *reg = (u16)(a) | 0xa000;
    } else if ((fc & 0xfc) == 0x50) {
        *reg = (u16)(a) | 0x9000;
    } else {
        *reg = (u16)(a) | 0x8000;
    }
    FUN_037c904c(irq);
}
