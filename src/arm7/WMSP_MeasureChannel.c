// flags: -O4,s -noThumb
#include "include/wm_sp_arm7.h"
#include "include/wl_request_arm7.h"
#include "include/os_wram_arm7.h"
#include "include/wm_work.h"
#include "include/nitro/wm/wm_sp.h"

extern int WlParam_SendSetAll(int command, void *work);
extern WlConfirm *WlReq_MlmePowerMgt(void *work, u16 mode, u16 wake, u16 dtim);
extern WlConfirm *WlReq_MlmeMeasChan(void *work, u16 mode, u16 threshold, u16 time, const void *channels);
typedef struct WMMeasureReq { u16 apiid; u16 mode; u16 threshold; u16 channel; u16 time; } WMMeasureReq;
typedef struct WMMeasureCallback { u16 apiid; u16 errcode; u16 wlCmdID; u16 wlResult; u16 channel; u16 ratio; } WMMeasureCallback;

void WMSP_MeasureChannel(WMMeasureReq *req)
{
    u8 channels[16];
    u16 mode;
    u16 state;
    u32 buffer[0x80];
    u16 threshold;
    WMMeasureCallback *m;
    u16 time;       // then the best channel
    WlRequest *work = (WlRequest *)buffer;
    u16 channel;    // then its busy ratio
    WlConfirm *r;
    WMStatus *status = wmspW.status;

    if (status->state != WM_STATE_IDLE) {
        m = FUN_037d14bc();
        m->apiid = 30;
        m->errcode = 3;
        FUN_037d1464(m);
        return;
    }
    r = WlReq_DevGetState(work);
    if (r->resultCode) {
        WMSP_ReplyMeasureChannelError(0x308, r->resultCode);
        return;
    }
    state = ((u16 *)r)[3];
    status->mode = 2;
    if (state == 0x10) {
        if (!WlParam_SendSetAll(10, work)) {
            return;
        }
        r = WlReq_DevClass1(work);
        if (r->resultCode) {
            WMSP_ReplyMeasureChannelError(0x303, r->resultCode);
            return;
        }
        status->state = WM_STATE_CLASS1;
        r = WlReq_MlmePowerMgt(work, 1, 0, 1);
        if (r->resultCode) {
            WMSP_ReplyMeasureChannelError(1, r->resultCode);
            return;
        }
        status->pwrMgtMode = 1;
    }
    mode = req->mode;
    threshold = req->threshold;
    channel = req->channel;
    time = req->time;
    FUN_037cb820(channels, 0, 16);
    channels[0] = channel;
    r = WlReq_MlmeMeasChan(work, mode, threshold, time, channels);
    if (r->resultCode) {
        WMSP_ReplyMeasureChannelError(10, r->resultCode);
        return;
    }
    time = ((u16 *)r)[4] & 0xff;
    channel = ((u16 *)r)[4] >> 8;
    r = WlReq_DevIdle(work);
    if (r->resultCode) {
        WMSP_ReplyMeasureChannelError(0x302, r->resultCode);
        return;
    }
    status->state = WM_STATE_IDLE;
    m = FUN_037d14bc();
    m->apiid = 30;
    m->errcode = 0;
    m->channel = time;
    m->ratio = channel;
    FUN_037d1464(m);
}
