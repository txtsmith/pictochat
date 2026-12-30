// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

extern int WlWork_FindStation(void *mac);
extern u16 WlWork_GetStationState(int idx);
extern int WlWork_GetStationTxRate(int idx);
extern void WlTx_QueueBroadcast(void *list, void *req);
extern void WlMem_CopyMac(void *dst, const void *src);
extern void WlWork_AddStationRef(void *frame);
extern void WlTx_StartQueue(int q);

typedef struct WlDataReq {
    u8 unk_00[0x10]; u16 reason; u16 aid; u16 tick; u16 length; u8 unk_18[6]; u16 rateReq; u16 rate; u16 macLen; u16 frameCtrl; u16 duration;
    u16 addr1[3]; u16 addr2[3]; u16 addr3[3];
} WlDataReq;

int WlMa_HandleData(WlDataReq *req)
{
    u16 *addr1;
    WlWork *w = WL_WORK;
    WlMacState *mac = &w->mac;
    WlMacCfg *cfg = &w->cfg;
    int aid;

    if (req->length > 0x5e4) {
        return 5;
    }
    if (cfg->mode == 1) {
        aid = WlWork_FindStation(req->addr1);
        if (aid == 0xff || WlWork_GetStationState(aid) != 0x40) {
            return 10;
        }
    } else {
        aid = mac->targetAid;
    }
    req->aid = aid;
    req->tick = *(u32 *)((u8 *)WL_WORK + 0x3ec);
    if (req->rateReq & 0xff) {
        req->rate = req->rateReq;
        req->rateReq = 0;
    } else {
        req->rate = WlWork_GetStationTxRate(aid);
    }
    if (req->length == 0) {
        req->frameCtrl = (mac->txReqMask | 0x40) & ~0x4000;
        req->macLen = 0x1c;
    } else {
        req->frameCtrl = mac->txReqMask;
        if (cfg->unk_18 == 0) {
            req->macLen = req->length + 0x1c;
        } else {
            req->macLen = req->length + 0x24;
        }
    }
    switch (cfg->mode) {
    case 1:
        WlMem_CopyMac(req->addr3, req->addr2);
        WlMem_CopyMac(req->addr2, mac->bssid);
        if (aid == 0) {
            WlTx_QueueBroadcast(&w->buf.requestList, req);
            if (!(WL_WORK->masks.activeMask & ~WL_WORK->masks.assocMask)) {
                WlTx_StartQueue(2);
            }
        } else {
            WlWork_AddStationRef(&req->reason);
            FUN_037c5a18(&w->buf.requestList, &w->buf.txList[0], (int)req);
            WlTx_StartQueue(0);
        }
        break;
    case 2:
    case 3:
        WlMem_CopyMac(req->addr3, req->addr1);
        WlMem_CopyMac(addr1 = req->addr1, mac->bssid);
        WlWork_AddStationRef(&req->reason);
        FUN_037c5a18(&w->buf.requestList, &w->buf.txList[0], (int)req);
        WlTx_StartQueue(0);
        break;
    }
    return 0x81;
}
