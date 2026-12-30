// flags: -O4,s
#include "include/wm_sp_arm7.h"
#include "include/os_wram_arm7.h"
#include "include/wl_request_arm7.h"
#include "include/nitro/wm/wm_sp.h"
#include "include/wm_work.h"

#pragma thumb off

extern WlConfirm *WlReq_SetParam020b(void *work, u16 v);
extern WlConfirm *WlReq_SetParam0216(void *work, u16 v);
extern WlConfirm *WlReq_MlmePowerMgt(void *work, u16 mode, u16 wake, u16 dtim);
extern WlConfirm *WlReq_MlmeJoin(void *work, u16 timeout, const void *desc);
extern WlConfirm *WlReq_MlmeAuth(void *work, const void *mac, u16 algorithm, u16 timeout);
extern WlConfirm *WlReq_MlmeAssoc(void *work, const void *mac, u16 listen, u16 timeout);
extern int WlParam_SendSetAll(int command, void *work);
typedef struct WMConnectCallback { u16 apiid; u16 errcode; u16 wlCmdID; u16 wlResult; u16 state; u16 aid; u16 reason; u16 unk_0e; u8 mac[6]; u16 parentSize; u16 childSize; } WMConnectCallback;
extern u32 FUN_037c87f4(u32 a, u32 b);
typedef struct WMJoinDesc { u16 head[10]; u8 ssid[24]; u8 rest[24]; } WMJoinDesc;

void WMSP_StartConnect(WMStartConnectReq *req)
{
    u8 rssi;
    WMConnectCallback *m;
    u16 powerSave;
    WlRequest *work;
    WMArm7Buf *buf;
    int channel;
    u32 state2;
    u32 buffer[0x80];
    u32 state;
    u32 n;
    u8 raw;
    WlConfirm *r;
    u16 mac[3];
    WMStatus *status;
    u16 mac2[3];
    WMJoinDesc desc;
    status = G_023180dc.status;
    work = (WlRequest *)buffer;
    buf = G_023180dc.wm7buf;
    if (status->state != WM_STATE_IDLE || (status->miscFlags & 1)) {
        m = FUN_037d14bc();
        m->apiid = 12;
        m->errcode = 3;
        m->state = 6;
        FUN_037d1464(m);
        return;
    }
    FUN_037cb8b4(req->pInfo, (&buf->connectPInfo), 0xc0);
    if ((&buf->connectPInfo)->gameInfoLength >= 0x10 && !((&buf->connectPInfo)->gameInfo.attribute & 1)) {
        m = FUN_037d14bc();
        m->apiid = 12;
        m->errcode = 11;
        m->state = 6;
        FUN_037d1464(m);
        return;
    }
    channel = 1 << (&buf->connectPInfo)->channel;
    if (!(channel & status->enableChannel) || !(0x1fff & (channel >> 1))) {
        m = FUN_037d14bc();
        m->apiid = 12;
        m->errcode = 6;
        m->state = 6;
        FUN_037d1464(m);
        return;
    }
    m = FUN_037d14bc();
    m->apiid = 12;
    m->errcode = 0;
    m->state = 6;
    FUN_037d1464(m);
    if (status->rate == 1) {
        if ((&buf->connectPInfo)->rateSet.basic & 1) {
            status->rate = 1;
        } else {
            status->rate = 2;
        }
    } else {
        if ((&buf->connectPInfo)->rateSet.basic & 2) {
            status->rate = 2;
        } else {
            status->rate = 1;
        }
    }
    if ((&buf->connectPInfo)->capaInfo & 0x20) status->preamble = 1; else status->preamble = 0;
    if ((&buf->connectPInfo)->gameInfoLength == 0) status->mode = 3; else status->mode = 2;
    if (!WlParam_SendSetAll(12, work)) {
        return;
    }
    r = WlReq_SetParam0216(work, 0);
    if (r->resultCode) {
        WMSP_ReplyStartConnectError(0x216, r->resultCode, 0);
        return;
    }
    if ((&buf->connectPInfo)->gameInfoLength < 0x10) {
        if ((&buf->connectPInfo)->beaconPeriod == 0) {
            n = 1;
        } else {
            n = FUN_037c87f4(10000, (&buf->connectPInfo)->beaconPeriod) + 1;
        }
        r = WlReq_SetParam020b(work, (u16)n > 0xff ? 0xff : (u16)n);
        if (r->resultCode) {
            WMSP_ReplyStartConnectError(0x20b, r->resultCode, 0);
            return;
        }
    }
    r = WlReq_DevClass1(work);
    if (r->resultCode) {
        WMSP_ReplyStartConnectError(0x303, r->resultCode, 0);
        return;
    }
    status->state = WM_STATE_CLASS1;
    powerSave = req->powerSave ? 1 : 0;
    r = WlReq_MlmePowerMgt(work, powerSave, 0, 1);
    if (r->resultCode) {
        WMSP_ReplyStartConnectError(1, r->resultCode, 0);
        return;
    }
    status->pwrMgtMode = powerSave;
    FUN_037cb8b4((&buf->connectPInfo), &desc, 0x40);
    if (status->mode == 2) {
        desc.head[5] = 0x20;
        desc.head[6] = (&buf->connectPInfo)->gameInfo.ggid;
        desc.head[7] = (&buf->connectPInfo)->gameInfo.ggid >> 16;
        desc.head[8] = (&buf->connectPInfo)->gameInfo.tgid;
        desc.head[9] = 0;
        FUN_037cb8b4(req->ssid, desc.ssid, 24);
    }
    r = WlReq_MlmeJoin(work, 2000, &desc);
    if (r->resultCode || ((u16 *)r)[3]) {
        WMSP_ReplyStartConnectError(3, r->resultCode, ((u16 *)r)[3]);
        return;
    }
    FUN_037cb8b4((u16 *)r + 4, status->parentMacAddress, 6);
    FUN_037cb8b4(status->parentMacAddress, mac, 6);
    r = WlReq_MlmeAuth(work, mac, req->authMode, 2000);
    if (r->resultCode == 12 && ((u16 *)r)[3] == 19) {
        m = FUN_037d14bc();
        m->apiid = 12;
        m->errcode = 12;
        m->state = 6;
        FUN_037d1464(m);
        return;
    }
    if (r->resultCode || ((u16 *)r)[3]) {
        WMSP_ReplyStartConnectError(4, r->resultCode, ((u16 *)r)[3]);
        return;
    }
    FUN_037cb8b4(status->parentMacAddress, mac2, 6);
    r = WlReq_MlmeAssoc(work, mac2, 1, 2000);
    state = FUN_037cb520();
    if (r->resultCode == 12 && ((u16 *)r)[3] == 19) {
        FUN_037cb534(state);
        m = FUN_037d14bc();
        m->apiid = 12;
        m->errcode = 12;
        m->state = 6;
        FUN_037d1464(m);
        return;
    }
    if (r->resultCode || ((u16 *)r)[3]) {
        FUN_037cb534(state);
        WMSP_ReplyStartConnectError(6, r->resultCode, ((u16 *)r)[3]);
        return;
    }
    status->aid = ((u16 *)r)[4];
    status->curr_tgid = (&buf->connectPInfo)->gameInfo.tgid;
    FUN_037cb774(1, status->portSeqNo, 16);
    raw = (&buf->connectPInfo)->rssi;
    if (raw & 2) {
        rssi = raw >> 2;
    } else {
        rssi = (raw >> 2) + 25;
    }
    status->linkLevel = WlRssi_ToLinkLevel(rssi);
    WlRssi_Fill(rssi);
    state2 = FUN_037cb520();
    status->child_bitmap = 1;
    status->mp_readyBitmap = 1;
    if (status->mp_lifeTimeTick) {
        status->mp_lastRecvTick[0] = FUN_037caa3c() | 1;
    }
    status->state = WM_STATE_CHILD;
    WMSP_SetParentMaxSize((&buf->connectPInfo)->gameInfo.parentMaxSize + ((&buf->connectPInfo)->gameInfo.attribute & 4 ? 42 : 0));
    WMSP_SetChildMaxSize((&buf->connectPInfo)->gameInfo.childMaxSize + ((&buf->connectPInfo)->gameInfo.attribute & 4 ? 6 : 0));
    FUN_037cb534(state2);
    status->beaconIndicateFlag = 1;
    m = FUN_037d14bc();
    m->apiid = 12;
    m->errcode = 0;
    m->state = 7;
    m->aid = status->aid;
    FUN_037cb8b4(status->parentMacAddress, m->mac, 6);
    m->parentSize = status->mp_parentSize;
    m->childSize = status->mp_childSize;
    FUN_037d1464(m);
    FUN_037cb534(state);
}
