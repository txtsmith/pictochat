// flags: -O4,s
#include "include/wm_sp_arm7.h"
#include "include/os_wram_arm7.h"
#include "include/wl_request_arm7.h"
#include "include/nitro/wm/wm_sp.h"
#include "include/wm_work.h"

#pragma opt_loop_invariants off
#pragma opt_rotateloops off
#pragma thumb off

extern WlConfirm *WlReq_MlmeDeauth(void *work, const void *mac, int reason);
extern WlConfirm *WlReq_MlmeReset(void *work, int mode);

typedef struct WMDisconnectCallback {
    u16 apiid;
    u16 errcode;
    u16 wlCmdID;
    u16 wlResult;
    u16 tryBitmap;
    u16 bitmap;
} WMDisconnectCallback;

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

typedef struct WMConnectCallback {
    u16 apiid;
    u16 errcode;
    u16 wlCmdID;
    u16 wlResult;
    u16 state;
    u16 aid;
    u16 reason;
    u16 unk_0e;
    u8 mac[6];
    u16 parentSize;
    u16 childSize;
} WMConnectCallback;

// Disconnects the AIDs in req->bitmap: a child leaves its parent, a parent
// deauthenticates each child. mode picks who is told (0: the caller's reply,
// otherwise an automatic disconnect); out, when given, gets the AIDs dropped.
int WMSP_DisconnectCore(WMDisconnectReq *req, int mode, u16 *out)
{
    u32 buffer[0x80];
    u16 mac[3];
    u16 childMac[3];
    int i;
    u32 state;
    BOOL stopped;
    u16 done;
    WlConfirm *r;
    WMConnectCallback *c;
    int n;
    int k;
    WMDisconnectCallback *m;
    WlRequest *work;
    u16 result;
    WMStatus *status;
    u16 bitmap;
    int bit;
    u16 reason;
    WMParentCallback *p;
    u16 aid;
    work = (WlRequest *)buffer;
    status = G_023180dc.status;
    bitmap = req->bitmap;
    reason = mode ? req->reason : 0;
    done = 0;
    stopped = 0;
    if (status->state == WM_STATE_MP_PARENT || status->state == WM_STATE_PARENT) {
        if (status->mp_flag == 1) {
            stopped = 1;
        }
    } else if (status->state == WM_STATE_MP_CHILD || status->state == WM_STATE_CHILD) {
        state = FUN_037cb520();
        if (status->child_bitmap == 0) {
            FUN_037cb534(state);
            if (mode == 0) {
                m = FUN_037d14bc();
                m->apiid = 13;
                m->errcode = 3;
                m->wlCmdID = 0;
                m->wlResult = 0;
                m->tryBitmap = bitmap;
                m->bitmap = 0;
                FUN_037d1464(m);
            }
            return 0;
        }
        if (status->mp_flag == 1) {
            status->mp_flag = 0;
            stopped = 1;
            WMSP_CancelVAlarm();
            WMSP_SetThreadPriorityLow();
            if (status->state == WM_STATE_MP_CHILD) {
                status->state = WM_STATE_CHILD;
            }
        }
        status->child_bitmap = 0;
        status->mp_readyBitmap = 0;
        status->ks_flag = 0;
        status->dcf_flag = 0;
        status->VSyncFlag = 0;
        FUN_037cb534(state);
    } else {
        if (mode == 0) {
            m = FUN_037d14bc();
            m->apiid = 13;
            m->errcode = 3;
            m->wlCmdID = 0;
            m->wlResult = 0;
            m->tryBitmap = bitmap;
            m->bitmap = 0;
            FUN_037d1464(m);
        }
        return 0;
    }
    if (status->state == WM_STATE_MP_CHILD || status->state == WM_STATE_CHILD) {
        FUN_037cb8b4(status->parentMacAddress, mac, 6);
        i = 0;
        while (i < 2) {
            r = WlReq_MlmeDeauth(work, mac, 3);
            result = r->resultCode;
            switch (result) {
            case 0:
            case 1:
                goto done;
            case 7:
            case 12:
                i++;
                break;
            default:
                if (mode) {
                    WMSP_AutoDisconnect(5, result, bitmap, 0);
                } else {
                    WMSP_ReplyDisconnectError(5, result, bitmap, 0);
                }
                if (stopped) {
                    WMSP_CleanSendQueue(1);
                }
                return 0;
            }
        }
    done:
        status->beaconIndicateFlag = 0;
        status->state = WM_STATE_CLASS1;
        done = 1;
        r = WlReq_MlmeReset(work, done);
        if (r->resultCode) {
            if (mode) {
                WMSP_AutoDisconnect(0, r->resultCode, bitmap, done);
            } else {
                WMSP_ReplyDisconnectError(0, r->resultCode, bitmap, done);
            }
            if (stopped) {
                WMSP_CleanSendQueue(1);
            }
            return 0;
        }
        r = WlReq_DevIdle(work);
        if (r->resultCode) {
            if (mode) {
                WMSP_AutoDisconnect(0x302, r->resultCode, bitmap, done);
            } else {
                WMSP_ReplyDisconnectError(0x302, r->resultCode, bitmap, done);
            }
            if (stopped) {
                WMSP_CleanSendQueue(1);
            }
            return 0;
        }
        status->state = WM_STATE_IDLE;
        status->wep_flag = 0;
        status->wepMode = 0;
        FUN_037cb820(status->wepKey, 0, sizeof(status->wepKey));
        WMSP_ResetSizeVars();
        if (mode == 1) {
            c = FUN_037d14bc();
            c->apiid = 12;
            c->errcode = 0;
            c->state = 9;
            c->reason = reason;
            c->aid = status->aid;
            FUN_037cb8b4(mac, c->mac, 6);
            c->parentSize = status->mp_parentSize;
            c->childSize = status->mp_childSize;
            FUN_037d1464(c);
        } else {
            WMSP_IndicateDisconnectionFromMyself(0, 0, mac);
        }
        if (stopped) {
            WMSP_CleanSendQueue(1);
        }
    } else {
        for (k = 1; k < 16; k++) {
            bit = 1U << k;
            if (!(bit & (status->child_bitmap & bitmap))) {
                continue;
            }
            aid = k;
            FUN_037cb8b4(status->childMacAddress[k - 1], childMac, 6);
            n = 0;
            while (n < 2) {
                r = WlReq_MlmeDeauth(work, childMac, 3);
                result = r->resultCode;
                if (result == 0) {
                    break;
                }
                switch (result) {
                case 7:
                case 12:
                    n++;
                    continue;
                default:
                    if (mode) {
                        WMSP_AutoDisconnect(5, result, bitmap, done);
                    } else {
                        WMSP_ReplyDisconnectError(5, result, bitmap, done);
                    }
                    if (stopped) {
                        WMSP_CleanSendQueue(1);
                    }
                    return 0;
                }
            }
            state = FUN_037cb520();
            if (status->child_bitmap & bit) {
                done |= 1 << aid;
                status->child_bitmap &= ~bit;
                status->mp_readyBitmap &= ~bit;
                status->mp_lastRecvTick[aid] = 0;
                FUN_037cb820(status->childMacAddress[k - 1], 0, 6);
                FUN_037cb534(state);
                if (mode == 1) {
                    p = FUN_037d14bc();
                    p->apiid = 8;
                    p->errcode = 0;
                    p->state = 9;
                    p->reason = reason;
                    p->aid = aid;
                    FUN_037cb8b4(childMac, p->mac, 6);
                    p->parentSize = status->mp_parentSize;
                    p->childSize = status->mp_childSize;
                    FUN_037d1464(p);
                } else {
                    WMSP_IndicateDisconnectionFromMyself(1, (u16)k, childMac);
                }
                if (stopped) {
                    WMSP_CleanSendQueue(bit);
                }
            } else {
                FUN_037cb534(state);
            }
        }
    }
    if (out) {
        *out = done;
    }
    return 1;
}
