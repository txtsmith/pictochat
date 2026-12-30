// flags: -O4,s
#include "include/wm_sp_arm7.h"
#include "include/os_wram_arm7.h"
#include "include/wl_request_arm7.h"
#include "include/nitro/wm/wm_sp.h"
#include "include/wm_work.h"

#pragma opt_propagation off
#pragma thumb off

typedef struct WMStartParentReq {
    u32 apiid;
    u32 powerSave;
} WMStartParentReq;

typedef struct WMParentCallback {
    u16 apiid;
    u16 errcode;
    u16 wlCmdID;
    u16 wlResult;
    u16 state;
    u8 mac[6];
    u16 aid;
    u16 reason;
    u8 unk_14[0x18];
    u16 parentSize;
    u16 childSize;
} WMParentCallback;

typedef struct WlSsid {
    u16 ggid[2];
    u16 tgid;
    u16 zero;
    u8 rest[0x18];
} WlSsid;

extern int WlParam_SendSetAll(int command, void *work);
extern WlConfirm *WlReq_MlmePowerMgt(void *work, u16 mode, u16 wakeUp, u16 receiveDtims);
extern WlConfirm *WlReq_MlmeStart(void *work, u16 ssidLength, const void *ssid, u16 beaconPeriod, u16 dtim, u16 channel, u16 basic, u16 rates, u16 infoLength, const void *info);
extern void WlBeacon_SetGameInfo(void *info, const void *param);

// Starts a parent: checks the state and the channel, sends the driver its
// parameters, then starts the beacon with the game info and an SSID made of the
// GGID and TGID.
void WMSP_StartParent(WMStartParentReq *req)
{
    u32 buffer[0x80];
    WMStatus *status = wmspW.status;
    u16 ssidLength;
    u8 info[0x80];
    WlSsid ssid;
    WlRequest *work = (WlRequest *)buffer;
    u32 powerSave;
    WlConfirm *r;
    u16 mode;
    WMParentParam *pparam;
    WMParentCallback *m;
    u32 enabled;

    if (status->state != WM_STATE_IDLE || (status->miscFlags & 1)) {
        m = FUN_037d14bc();
        m->apiid = 8;
        m->errcode = 3;
        m->state = 0;
        FUN_037d1464(m);
        return;
    }
    powerSave = req->powerSave;
    if (!(status->allowedChannel & ((1 << status->pparam.channel) >> 1))) {
        m = FUN_037d14bc();
        m->apiid = 8;
        m->errcode = 6;
        m->state = 0;
        FUN_037d1464(m);
        return;
    }
    status->mode = 1;
    status->aid = 0;
    enabled = FUN_037cb520();
    status->child_bitmap = 0;
    status->mp_readyBitmap = 0;
    FUN_037cb534(enabled);
    status->preamble = 1;
    if (!WlParam_SendSetAll(8, work)) {
        return;
    }
    r = WlReq_DevClass1(work);
    if (r->resultCode) {
        WMSP_ReplyStartParentError(0x303, r->resultCode);
        return;
    }
    mode = powerSave ? 1 : 0;
    r = WlReq_MlmePowerMgt(work, mode, 0, 1);
    if (r->resultCode) {
        WMSP_ReplyStartParentError(1, r->resultCode);
        return;
    }
    status->pwrMgtMode = mode;
    pparam = &status->pparam;
    FUN_037cb774(0, info, sizeof(info));
    WlBeacon_SetGameInfo(info, pparam);
    FUN_037cb774(0, &ssid, sizeof(ssid));
    ((vu16 *)&ssid)[0] = pparam->ggid;
    ((vu16 *)&ssid)[1] = pparam->ggid >> 16;
    ((vu16 *)&ssid)[2] = pparam->tgid;
    ((vu16 *)&ssid)[3] = 0;
    ssidLength = sizeof(ssid);
    r = WlReq_MlmeStart(work, ssidLength, &ssid, pparam->beaconPeriod, 2, pparam->channel, 3, 3, pparam->userGameInfoLength + 16, info);
    if (r->resultCode) {
        WMSP_ReplyStartParentError(9, r->resultCode);
        return;
    }
    WMSP_SetParentMaxSize(pparam->parentMaxSize + (pparam->KS_Flag ? 42 : 0));
    WMSP_SetChildMaxSize(pparam->childMaxSize + (pparam->KS_Flag ? 6 : 0));
    m = FUN_037d14bc();
    status->state = WM_STATE_PARENT;
    m->apiid = 8;
    m->errcode = 0;
    m->state = 0;
    m->parentSize = status->mp_parentSize;
    m->childSize = status->mp_childSize;
    FUN_037d1464(m);
    status->beaconIndicateFlag = 1;
}
