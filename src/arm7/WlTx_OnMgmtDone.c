// flags: -O4,s
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

#pragma thumb off

extern void WlTx_StartQueue(int q);
extern u16 WlWork_GetStationState(int idx);
extern u32 WlWork_GetTxPendingBit(u32 bit);
extern void WlWork_ClearStationFlag(u32 bit);
extern void WlWork_FreeStation(int idx);
extern int WlInd_PostAssoc(void *mac, u32 seq, void *ie);
extern int WlInd_PostReassoc(void *mac, u16 b, void *ie);
extern int WlInd_PostAuth(void *mac, u16 arg);
extern int WlInd_PostDeauth(void *mac, u16 arg);
extern u16 *WlTx_BuildDeauth(void *dest, u16 reason, int check);
extern void WlTx_QueueMgmt(void *frame);
extern void WlWork_DropLink(void);
extern void WlTask_CompleteRequest(void);
extern void WlWork_RemoveStation(int idx);
extern void WlWork_ReleaseStationRef(void *frame);
extern void WlWork_SetStationState(u16 aid, int state);

typedef struct WlTxFrame {
    u16 reason; u16 aid; u8 unk_04[4]; u16 result; u16 unk_0a; u16 rate; u16 pad; u16 unk_10; u16 bodyLen;
    u16 frameCtrl; u16 duration; u16 addr1[3]; u16 addr2[3]; u16 addr3[3]; u16 seq; u16 body[8];
} WlTxFrame;

typedef struct WlCurReq { u16 code; u16 unk_02; void *arg; u8 unk_08[0x14]; u16 *reply; } WlCurReq;

// A management frame has been sent (or given up on): updates the counters and the station it went to.
void WlTx_OnMgmtDone(WlTxFrame *frame, int restart)
{
    WlWork *w = WL_WORK;
    u16 *deauth;
    WlMacState *mac = &w->mac;
    WlCurReq *cur = (WlCurReq *)((u8 *)w + 0x404);
    BufList *list = &w->buf.txList[1];
    u32 type;
    u32 i;
    int aid = frame->aid;

    if (!(frame->result & 2)) {
        w->txOkCount++;
        if (frame->addr1[0] & 1) {
            w->txMulticastCount++;
        } else {
            w->txUnicastCount++;
        }
        if (WlWork_GetTxPendingBit(aid) && !(frame->frameCtrl & 0x2000)) {
            WlWork_ClearStationFlag(aid);
        }
    } else {
        w->txErrorCount++;
    }
    if ((u32)(frame->frameCtrl << 17) >> 31) {
        w->txProtectedCount++;
    }
    *(u32 *)w->unk_544 += (u8)frame->rate;
    type = frame->frameCtrl & 0xfc;
    switch (type) {
    case 0xb0:
        if (aid == 0) {
            break;
        }
        if (frame->result & 2) {
            break;
        }
        if (frame->body[0] == 0 && frame->body[1] == 2 && frame->body[2] == 0) {
            WlWork_SetStationState(aid, 0x30);
            WlInd_PostAuth(frame->addr1, frame->body[0]);
        } else if (frame->body[0] == 1 && frame->body[1] == 4 && frame->body[2] == 0) {
            WlWork_SetStationState(aid, 0x30);
            WlInd_PostAuth(frame->addr1, frame->body[0]);
        }
        break;
    case 0x10:
    case 0x30:
        if (aid == 0) {
            break;
        }
        if (!(frame->result & 2)) {
            if (frame->body[1] == 0 && WlWork_GetStationState(aid) == 0x30) {
                WlWork_SetStationState(aid, 0x40);
                if (type == 0x10) {
                    WlInd_PostAssoc(frame->addr1, frame->body[2], (u8 *)&frame->frameCtrl + frame->bodyLen);
                } else {
                    WlInd_PostReassoc(frame->addr1, frame->body[2], (u8 *)&frame->frameCtrl + frame->bodyLen);
                }
            }
        } else {
            WlWork_FreeStation((u16)aid);
            deauth = WlTx_BuildDeauth(frame->addr1, 1, 0);
            if (deauth) {
                deauth[0] = 2;
                if (restart) {
                    WlTx_QueueMgmt(deauth);
                    WlTx_StartQueue(1);
                } else {
                    WlTx_QueueMgmt(deauth);
                }
            }
        }
        break;
    case 0xa0:
        if (mac->mode == 1) {
            if (aid) {
                if (WlWork_GetStationState(aid) > 0x30) {
                    WlWork_SetStationState(aid, 0x30);
                }
            } else if (frame->addr1[0] & 1) {
                for (i = 1; i < WL_WORK->cfg.stationCount; i++) {
                    if (WlWork_GetStationState(i) > 0x30) {
                        WlWork_SetStationState(i, 0x30);
                    }
                }
            }
        } else if (mac->state > 0x30) {
            FUN_037c62c0(0x30);
            WlWork_DropLink();
        }
        if (cur->code == 0x71 && frame == cur->arg) {
            if (!(frame->result & 2)) { cur->reply[2] = 0; } else { cur->reply[2] = 12; }
            cur->code = 0;
            WlTask_CompleteRequest();
        }
        break;
    case 0xc0:
        if (mac->mode == 1) {
            if (aid) {
                if (WlWork_GetStationState(aid) > 0x20) {
                    WlWork_SetStationState(aid, 0x20);
                }
            } else if (frame->addr1[0] & 1) {
                for (i = 1; i < WL_WORK->cfg.stationCount; i++) {
                    if (WlWork_GetStationState(i) > 0x20) {
                        WlWork_SetStationState(i, 0x20);
                    }
                }
            }
        } else if (mac->state > 0x20) {
            FUN_037c62c0(0x20);
            WlWork_DropLink();
        }
        if (cur->code == 0x41 && frame == cur->arg) {
            if (!(frame->result & 2)) { cur->reply[2] = 0; } else { cur->reply[2] = 12; }
            cur->code = 0;
            WlTask_CompleteRequest();
        }
        if (frame->reason == 1) {
            if (aid) {
                WL_WORK->masks.lostMask &= ~(1 << aid);
                WlWork_RemoveStation((u16)aid);
            }
            WlInd_PostDeauth(frame->addr1, 1);
        } else if (frame->reason == 2) {
            WlInd_PostDeauth(frame->addr1, frame->body[0]);
        }
        break;
    }
    WlWork_ReleaseStationRef(frame);
    FUN_037c5998(list, (u8 *)frame - 0x10);
    WL_WORK->tx.slot[1].active = 0;
    if (restart && list->count) {
        WlTx_StartQueue(1);
    }
}
