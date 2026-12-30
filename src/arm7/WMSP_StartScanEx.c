// flags: -O4,s
#include "include/wm_sp_arm7.h"
#include "include/os_wram_arm7.h"
#include "include/wl_request_arm7.h"
#include "include/wm_work.h"
#include "include/nitro/wm/wm_sp.h"

#pragma opt_lifetimes off
#pragma opt_dead_assignments off
#pragma always_inline on
#pragma thumb off

extern WlConfirm *WlReq_SetParam020e(void *work, u16 v);
extern WlConfirm *WlReq_SetParam020d(void *work, const void *v);
extern WlConfirm *WlReq_MlmePowerMgt(void *work, u16 mode, u16 wake, u16 dtim);
extern WlConfirm *WlReq_MlmeScan(void *work, u32 size, const void *bssid, u16 ssidLength, const void *ssid, u16 type, const void *channels, u16 time);
extern int WlParam_SendSetAll(int command, void *work);

typedef struct WMScanExReq {
    u16 apiid;
    u16 channelList;
    WMBssDesc *scanBuf;
    u16 scanBufSize;
    u16 maxChannelTime;
    u8 bssid[6];
    u16 scanType;
    u16 ssidLength;
    u8 ssid[0x20];
    u16 ssidMatchLength;
} WMScanExReq;

typedef struct WMScanExCallback {
    u16 apiid;
    u16 errcode;
    u16 wlCmdID;
    u16 wlResult;
    u16 state;
    u16 channelList;
    u16 unk_0c;
    u16 bssDescCount;
    WMBssDesc *bssDesc[16];
    u16 linkLevel[16];
} WMScanExCallback;

typedef struct WlScanConfirm {
    u16 code;
    u16 length;
    u16 resultCode;
    u16 foundMap;
    u16 count;
    u16 desc[1];
} WlScanConfirm;

static inline BOOL HasSsid(WMBssDesc *d)
{
    int i;
    if (d->ssidLength == 0) {
        return 0;
    }
    if (d->ssidLength > 0x20) {
        return 0;
    }
    for (i = 0; i < d->ssidLength; i++) {
        if (d->ssid[i]) {
            return 1;
        }
    }
    return 0;
}

void WMSP_StartScanEx(WMScanExReq *req)
{
    u16 ssidLength;
    u16 scanType;
    u8 ssid[0x20];
    WlScanConfirm *s;
    WMStatus *status;
    WMScanExCallback *m;
    int k;
    u16 n;
    u8 mask[0x20];
    u16 matchLength;
    u16 useMask;
    u16 bssid[3];
    u16 i;
    WMBssDesc *src;
    u32 buffer[0x116];
    WlRequest *work;
    u8 channels[16];
    u32 bytes;
    WMBssDesc *dst;
    u16 size;
    u16 maxTime;
    u32 rssi;
    int bitmap;
    WlConfirm *r;
    work = (WlRequest *)buffer;
    status = G_023180dc.status;
    if (status->state != WM_STATE_IDLE && status->state != WM_STATE_CLASS1 && status->state != WM_STATE_SCAN) {
        m = FUN_037d14bc();
        m->apiid = 38;
        m->errcode = 3;
        m->state = 4;
        FUN_037d1464(m);
        return;
    }
    status->pInfoBuf = req->scanBuf;
    bitmap = req->channelList;
    status->scan_channel = bitmap;
    maxTime = req->maxChannelTime;
    FUN_037cb8b4(req->bssid, bssid, 6);
    matchLength = req->ssidMatchLength;
    switch (req->scanType) {
    case 2:
        useMask = 1;
        scanType = 0;
        break;
    case 3:
        useMask = 1;
        scanType = 1;
        break;
    default:
        scanType = req->scanType;
        useMask = 0;
        break;
    }
    ssidLength = req->ssidLength;
    FUN_037cb8b4(req->ssid, ssid, 0x20);
    size = req->scanBufSize;
    if (bssid[0] != 0xffff && (bssid[0] & 1)) {
        bssid[0] &= ~1;
    }
    bitmap = status->enableChannel & (u16)(bitmap << 1);
    if (bitmap == 0 || ((status->miscFlags & 1) && scanType != 1) || req->scanBuf == 0 || ((u32)req->scanBuf & 3) || req->scanBufSize < 0x40) {
        m = FUN_037d14bc();
        m->apiid = 38;
        m->errcode = 6;
        m->state = 4;
        FUN_037d1464(m);
        return;
    }
    status->mode = 2;
    r = WlReq_DevGetState(work);
    if (r->resultCode) {
        WMSP_ReplyStartScanError(0x308, r->resultCode, 1);
        return;
    }
    if (((u16 *)r)[3] == 0x10) {
        if (!WlParam_SendSetAll(38, work)) {
            return;
        }
        r = WlReq_DevClass1(work);
        if (r->resultCode) {
            WMSP_ReplyStartScanError(0x303, r->resultCode, 1);
            return;
        }
        status->state = WM_STATE_CLASS1;
        r = WlReq_MlmePowerMgt(work, 1, 0, 1);
        if (r->resultCode) {
            WMSP_ReplyStartScanError(1, r->resultCode, 1);
            return;
        }
        status->pwrMgtMode = 1;
    }
    if (scanType == 0) {
        if (status->preamble == 1) {
            r = WlReq_SetParam020e(work, 0);
            if (r->resultCode) {
                WMSP_ReplyStartScanError(0x20e, r->resultCode, 1);
                return;
            }
            status->preamble = 0;
        }
    } else {
        if (status->preamble == 0) {
            r = WlReq_SetParam020e(work, 1);
            if (r->resultCode) {
                WMSP_ReplyStartScanError(0x20e, r->resultCode, 1);
                return;
            }
            status->preamble = 1;
        }
    }
    if (useMask == 1) {
        FUN_037cb820(mask, 0xff, 0x20);
        if (matchLength <= 0x20) {
            FUN_037cb820(mask, 0, matchLength);
        }
        r = WlReq_SetParam020d(work, mask);
        if (r->resultCode) {
            WMSP_ReplyStartScanError(0x20d, r->resultCode, 1);
            return;
        }
    }
    n = 0;
    status->state = WM_STATE_SCAN;
    FUN_037cb820(channels, 0, 16);
    for (i = 1; i < 15; i++) {
        if (bitmap & (1 << i)) {
            channels[n++] = i;
        }
    }
    s = (WlScanConfirm *)WlReq_MlmeScan(work, size - FUN_037c8a00(size - 64, 66) * 2 + 94, bssid, ssidLength, ssid, scanType, channels, maxTime);
    if (s->resultCode) {
        WMSP_ReplyStartScanError(2, s->resultCode, 1);
        return;
    }
    m = FUN_037d14bc();
    if (s->count == 0) {
        m->apiid = 38;
        m->errcode = 0;
        m->state = 4;
        m->bssDescCount = 0;
        m->channelList = bitmap >> 1;
    } else {
        dst = status->pInfoBuf;
        src = (WMBssDesc *)s->desc;
        FUN_037cb774(0, dst, size);
        for (k = 0; k < s->count; k++) {
            bytes = (u16)(src->length << 1);
            FUN_037cb8b4(src, dst, bytes);
            if (ssidLength != 0 && !HasSsid(dst)) {
                dst->ssidLength = ssidLength;
                FUN_037cb8b4(ssid, dst->ssid, 0x20);
            }
            m->bssDesc[k] = dst;
            rssi = WMSP_GetScanRssi8((u8)src->rssi);
            m->linkLevel[k] = WlRssi_ToLinkLevel(rssi);
            WMSP_AddScanRssiToPool(rssi);
            src = (WMBssDesc *)((u8 *)src + bytes);
            dst = (WMBssDesc *)((u8 *)dst + bytes);
            if ((u32)dst & 2) {
                dst = (WMBssDesc *)(((u32)dst + 2) & ~3);
            }
        }
        m->apiid = 38;
        m->errcode = 0;
        m->state = 5;
        m->bssDescCount = s->count;
        m->channelList = bitmap >> 1;
    }
    FUN_037d1464(m);
}
