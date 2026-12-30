// flags: -O4,s -noThumb
#include "include/wm_sp_arm7.h"
#include "include/wl_request_arm7.h"
#include "include/os_wram_arm7.h"
#include "include/wm_work.h"
#include "include/nitro/wm/wm_sp.h"

extern WlConfirm *WlReq_MlmeDeauth(void *work, const void *mac, int reason);
extern WlConfirm *WlReq_MlmeReset(void *work, int mode);
extern WlConfirm *WlReq_SetParam020e(void *work, u16 v);
extern WlConfirm *WlReq_Code0309(void *work, u16 a, u16 b, u16 c, u16 d);

void WMSP_Reset(void)
{
    BOOL stopped = FALSE;
    u32 state;
    BOOL parent;
    u16 st;
    u16 bitmap;
    int i;
    WMStatus *status = wmspW.status;
    u32 buffer[0x80];
    WlRequest *work = (WlRequest *)buffer;
    u16 mac[3];
    u16 all[3];
    WlConfirm *r;
    u16 wlState;
    u16 mode;
    WMCallback *m;

    state = FUN_037cb520();
    if (status->mp_flag == TRUE) {
        status->mp_flag = FALSE;
        stopped = TRUE;
        WMSP_CancelVAlarm();
        WMSP_SetThreadPriorityLow();
        if (status->state == WM_STATE_MP_CHILD) {
            status->state = WM_STATE_CHILD;
        } else if (status->state == WM_STATE_MP_PARENT) {
            status->state = WM_STATE_PARENT;
        }
    }
    st = status->state;
    if (st == WM_STATE_PARENT || st == WM_STATE_CHILD) {
        parent = st == WM_STATE_PARENT ? TRUE : FALSE;
        bitmap = status->child_bitmap;
    } else {
        bitmap = 0;
    }
    status->child_bitmap = 0;
    status->mp_readyBitmap = 0;
    status->ks_flag = FALSE;
    status->dcf_flag = FALSE;
    status->VSyncFlag = FALSE;
    status->beaconIndicateFlag = 0;
    FUN_037cb534(state);
    if (stopped) {
        WMSP_CleanSendQueue(0xffff);
    }
    if (parent) {
        status->pparam.entryFlag = 0;
    }
    if (bitmap) {
        for (i = 0; i < 16; i++) {
            if (bitmap & (1 << i)) {
                WMSP_IndicateDisconnectionFromMyself(parent, (u16)i, i == 0 ? status->parentMacAddress : status->childMacAddress[i - 1]);
            }
        }
    }
    FUN_037cb820(status->childMacAddress, 0, sizeof(status->childMacAddress));
    r = WlReq_DevGetState(work);
    if (r->resultCode) {
        WMSP_ReplyResetError(0x308, r->resultCode);
        return;
    }
    wlState = ((u16 *)r)[3];
    r = WlReq_GetMacMode(work);
    if (r->resultCode) {
        WMSP_ReplyResetError(0x284, r->resultCode);
        return;
    }
    mode = ((u16 *)r)[3];
    switch (wlState) {
    case 0x40:
    case 0x30:
        if (mode == 2 || mode == 3) {
            FUN_037cb8b4(status->parentMacAddress, mac, 6);
            i = 0;
            while (i < 2) {
                r = WlReq_MlmeDeauth(work, mac, 3);
                switch (r->resultCode) {
                case 0:
                    status->state = WM_STATE_CLASS1;
                    goto deauthed;
                case 7:
                case 12:
                    i++;
                    continue;
                default:
                    goto deauthed;
                }
            }
        } else if (mode == 1) {
            FUN_037cb820(all, 0xff, 6);
            r = WlReq_MlmeDeauth(work, all, 3);
            if (r->resultCode == 0) {
                status->state = WM_STATE_CLASS1;
            }
        }
    deauthed:
    case 0x20:
        r = WlReq_MlmeReset(work, 1);
        if (r->resultCode) {
            WMSP_ReplyResetError(0, r->resultCode);
            return;
        }
    case 0:
        r = WlReq_DevIdle(work);
        if (r->resultCode) {
            WMSP_ReplyResetError(0x302, r->resultCode);
            return;
        }
    case 0x10:
        if (status->preamble == 0) {
            r = WlReq_SetParam020e(work, 1);
            if (r->resultCode) {
                WMSP_ReplyResetError(0x20e, r->resultCode);
                return;
            }
            status->preamble = 1;
        }
        status->state = WM_STATE_IDLE;
        status->wep_flag = FALSE;
        WMSP_ResetSizeVars();
        break;
    case 0x11:
    case 0x12:
        if (mode == 0) {
            r = WlReq_Code0309(work, 0, 0, 20, 1);
            if (r->resultCode) {
                WMSP_ReplyResetError(0x309, r->resultCode);
                return;
            }
        }
        r = WlReq_DevIdle(work);
        if (r->resultCode) {
            WMSP_ReplyResetError(0x302, r->resultCode);
            return;
        }
        status->state = WM_STATE_IDLE;
        break;
    default:
        WMSP_ReplyResetError(0x308, 0);
        return;
    }
    m = FUN_037d14bc();
    m->apiid = 1;
    m->errcode = 0;
    FUN_037d1464(m);
}
