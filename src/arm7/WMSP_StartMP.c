// flags: -O4,s
#include "include/wm_sp_arm7.h"
#include "include/os_wram_arm7.h"
#include "include/wl_request_arm7.h"
#include "include/os_tick.h"
#include "include/nitro/wm/wm_sp.h"
#include "include/wm_work.h"

#pragma opt_dead_assignments off
#pragma thumb off
#pragma always_inline on

typedef struct WMStartMPReply {
    u16 apiid;
    u16 errcode;
    u16 state;
    u16 wlResult;
} WMStartMPReply;

extern WlConfirm *WlReq_SetParam0216(void *work, u16 v);

// The request's value for a field its mask selects, else the current setting.
#define MP_OR(a, b, c) ((mask & (a)) ? (b) : (c))

static inline void Reply(u16 errcode)
{
    WMStartMPReply *m = FUN_037d14bc();
    m->apiid = 14;
    m->errcode = errcode;
    m->state = 10;
    FUN_037d1464(m);
}

static inline BOOL StopMP(WMStatus *status)
{
    BOOL wasRunning = FALSE;
    if (status->mp_flag) {
        status->mp_flag = FALSE;
        wasRunning = TRUE;
    }
    return wasRunning;
}

static inline void ReplyStartMP(u16 api, u16 errcode)
{
    WMStartMPReply *m = FUN_037d14bc();
    m->apiid = api;
    m->errcode = errcode;
    m->state = 10;
    FUN_037d1464(m);
}

// Starts MP: checks the buffers and the channel, applies the parameters the
// request carries, sets up the exchange state and arms the V-alarm.
void WMSP_StartMP(WMStartMPReq *req)
{
    u16 freq;
    WMStartMPReply *m;
    u32 buffer[0x80];
    u32 *recvBuf;
    u32 recvBufSize;
    u32 *sendBuf;
    u16 minFreq;
    u32 sendBufSize;
    u16 maxFreq;
    u32 enabled;
    WMSPWork *w;
    OSTick tick;
    u32 size;
    int i;
    u32 mask;
    WMStatus *status;
    u32 en;
    u16 errcode;
    WlConfirm *r;
    WMStatus *st;
    w = &wmspW;
    status = wmspW.status;
    recvBuf = req->recvBuf;
    recvBufSize = req->recvBufSize;
    sendBuf = req->sendBuf;
    sendBufSize = req->sendBufSize;
    errcode = 0;
    if (!status->mp_ignoreSizePrecheckMode) {
        if (sendBufSize < ((status->mp_maxSendSize + 31) & ~31)) {
            errcode = 6;
        }
        if (status->aid == 0) {
            size = ((status->mp_maxRecvSize + 12) * status->pparam.maxEntry + 41) & ~31;
        } else {
            size = (status->mp_maxRecvSize + 81) & ~31;
        }
        if (recvBufSize < size) {
            errcode = 6;
        }
    }
    if (status->mode == 2) {
        if (!(status->allowedChannel & ((1 << w->wm7buf->connectPInfo.channel) >> 1))) {
            errcode = 6;
        }
    }
    if (errcode != 0) {
        Reply(errcode);
        return;
    }
    if (StopMP(status)) {
        WMSP_CleanSendQueue(0xffff);
    }
    WMSP_InitSendQueue();
    enabled = FUN_037cb520();
    WMSP_SetMPParameterCore((WMMPParam *)req->param, NULL);
    mask = req->tmpParam.mask;
    st = wmspW.status;
    if (st->state != WM_STATE_MP_PARENT && st->state != WM_STATE_MP_CHILD) {
        en = FUN_037cb520();
        maxFreq = MP_OR(4, req->tmpParam.maxFrequency, st->mp_maxFreq);
        if (maxFreq == 0) {
            maxFreq = 16;
        }
        minFreq = MP_OR(1, req->tmpParam.minFrequency, st->mp_minFreq);
        if (minFreq == 0) {
            minFreq = 16;
        }
        if (minFreq > maxFreq) {
            minFreq = maxFreq;
        }
        freq = MP_OR(2, req->tmpParam.frequency, st->mp_freq);
        if (freq == 0) {
            freq = 16;
        }
        if (freq > maxFreq) {
            freq = maxFreq;
        }
        st->mp_current_maxFreq = maxFreq;
        st->mp_current_minFreq = minFreq;
        st->mp_current_freq = freq;
        if (st->mp_count > maxFreq) {
            st->mp_count = maxFreq;
        }
        st->mp_current_defaultRetryCount = MP_OR(0x200, req->tmpParam.defaultRetryCount, st->mp_defaultRetryCount);
        st->mp_current_minPollBmpMode = MP_OR(0x400, req->tmpParam.minPollBmpMode, st->mp_minPollBmpMode);
        st->mp_current_singlePacketMode = MP_OR(0x800, req->tmpParam.singlePacketMode, st->mp_singlePacketMode);
        st->mp_current_ignoreFatalErrorMode = MP_OR(0x1000, req->tmpParam.ignoreFatalErrorMode, st->mp_ignoreFatalErrorMode);
        FUN_037cb534(en);
    }
    if (status->state == WM_STATE_PARENT || status->state == WM_STATE_CHILD) {
        status->mp_waitAckFlag = 0;
        status->mp_vsyncOrderedFlag = 0;
        status->mp_vsyncFlag = 1;
        status->mp_newFrameFlag = 0;
        status->mp_pingFlag = 0;
        status->mp_pingCounter = 60;
        status->sendQueueInUse = FALSE;
        status->mp_setDataFlag = 0;
        status->mp_sentDataFlag = 0;
        status->mp_bufferEmptyFlag = 0;
        status->mp_isPolledFlag = 0;
        status->mp_resumeFlag = 0;
        status->mp_recvBuf[0] = recvBuf;
        status->mp_recvBufSize = recvBufSize;
        status->mp_recvBuf[1] = (u8 *)recvBuf + recvBufSize;
        status->mp_recvBufSel = 0;
        status->mp_sendBuf = (u16 *)sendBuf;
        status->mp_sendBufSize = sendBufSize;
        status->mp_count = 0;
        status->mp_limitCount = 0;
        status->mp_prevPollBitmap = 0;
        status->mp_prevWmHeader = 0;
        status->minRssi = 0xffff;
        status->rssiCounter = 1;
        tick = FUN_037caa3c() | 1;
        for (i = 0; i < 16; i++) {
            status->mp_lastRecvTick[i] = tick;
        }
        WMSP_SetThreadPriorityHigh();
        status->valarm_queuedFlag = 0;
        WMSP_SetVAlarm();
        if (status->state == WM_STATE_CHILD) {
            status->state = WM_STATE_MP_CHILD;
        } else if (status->state == WM_STATE_PARENT) {
            status->state = WM_STATE_MP_PARENT;
        }
        Reply(0);
        status->mp_flag = TRUE;
        FUN_037cb534(enabled);
        r = WlReq_SetParam0216(buffer, 1);
        if (r->resultCode != 0) {
            m = FUN_037d14bc();
            m->apiid = 14;
            m->errcode = 1;
            m->state = 0x216;
            m->wlResult = r->resultCode;
            FUN_037d1464(m);
        }
    } else {
        FUN_037cb534(enabled);
        ReplyStartMP(14, 3);
    }
}
