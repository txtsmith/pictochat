// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

extern void WlWork_AddStationRef(void *req);
extern int WlTx_OnMgmtDone(void *frame, int a1);
extern void WlTx_ConfirmData(BufList *list, void *node);
extern void WlTx_StartQueue(int q);
extern void WlHw_ClearStationBit(int sel);

#define W_TXREQ_SET (*(volatile u16 *)0x048080ac)
#define W_TXREQ_SET2 (*(volatile u16 *)0x048080ae)

typedef struct WlFc { u16 pad : 2; u16 type : 2; u16 sub : 4; u16 r : 5; u16 pwr : 1; u16 r2 : 2; } WlFc;

void WlTx_OnBroadcastDone(u8 *frame, int restart)
{
    WlBufMan *buf = &WL_WORK->buf;

    WL_WORK->txMulticastCount++;
    if (((WlFc *)(frame + 0x14))->type == 0) {
        WlWork_AddStationRef(frame);
        FUN_037c5a18(&buf->txList[2], &buf->txList[1], (int)(frame - 0x10));
        WlTx_OnMgmtDone(frame, 0);
    } else {
        WlTx_ConfirmData(&buf->txList[2], frame - 0x10);
    }
    WL_WORK->tx.slot[2].active = 0;
    if (!((WlFc *)&WL_WORK->tx.slot[2].macFrame->frameCtrl)->pwr) {
        W_TXREQ_SET = 8;
        W_TXREQ_SET2 = 5;
        if (restart) {
            if (buf->txList[1].count) {
                WlTx_StartQueue(1);
            }
            if (buf->txList[0].count) {
                WlTx_StartQueue(0);
            }
        }
    }
    if (buf->txList[2].count) {
        if (restart) {
            WlTx_StartQueue(2);
        }
    } else {
        WlHw_ClearStationBit(0);
    }
}
