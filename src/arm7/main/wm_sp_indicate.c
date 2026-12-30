// flags: -O4,s -noThumb
#include "include/wm_sp_arm7.h"
#include "include/wl_request_arm7.h"
#include "include/nds/types.h"
#include "include/os_wram_arm7.h"
#include "include/nitro/wm/wm_sp.h"
#include "include/wm_work.h"
#include "include/os_alarm.h"
#include "include/os_tick.h"

#pragma push
#pragma thumb off
#pragma always_inline on

extern OSAlarm G_038071d8;
extern OSAlarm G_03807204;
extern void FUN_02302e54(void *arg);
extern void FUN_02302dc0(void *arg);
extern void FUN_02302eec(void *arg);

typedef struct WlInd {
    u16 unk[6];
    u16 code;
    u16 unk_0e;
} WlInd;

#define MH(o) (*(u16 *)((u8 *)msg + (o)))
#define MB(o) (*((u8 *)msg + (o)))
#define MP(o) ((u8 *)msg + (o))

typedef struct WMInd {
    u16 apiid;
    u16 errcode;
    u16 state;
    u16 reason;
    u16 v8;
    u16 va;
    u16 data[64];
} WMInd;

typedef struct WMParentCb {
    u16 apiid;
    u16 errcode;
    u16 wlCmdID;
    u16 wlResult;
    u16 state;
    u8 mac[6];
    u16 aid;
    u16 reason;
    u8 ssid[24];
    u16 parentSize;
    u16 childSize;
} WMParentCb;

typedef struct WMConnectCb {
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
} WMConnectCb;

typedef struct WMMPCb {
    u16 apiid;
    u16 errcode;
    u16 state;
    u16 pad;
    void *buf;
    u16 timeStamp;
    u16 rate;
    u8 dst[6];
    u8 src[6];
    u16 v1c;
    u16 v1e;
    u16 v20;
} WMMPCb;

static inline void Indicate(u16 errcode, u16 state)
{
    WMInd *cb = FUN_037d14bc();
    cb->apiid = 0x80;
    cb->errcode = errcode;
    cb->state = state;
    FUN_037d1464(cb);
}

static inline void IndicateR(u16 errcode, u16 state, u16 reason)
{
    WMInd *cb = FUN_037d14bc();
    cb->apiid = 0x80;
    cb->errcode = errcode;
    cb->state = state;
    cb->reason = reason;
    FUN_037d1464(cb);
}

static inline void MpReply(u16 errcode, u16 state, void *buf)
{
    WMMPCb *cb = FUN_037d14bc();
    cb->apiid = 14;
    cb->errcode = errcode;
    cb->state = state;
    cb->buf = buf;
    FUN_037d1464(cb);
}

static inline u16 MpCounter(void)
{
    u16 lo = *(vu16 *)0x048080f8;
    u16 hi = *(vu16 *)0x048080fa;
    u16 v;
    u16 lo2 = *(vu16 *)0x048080f8;
    if (lo > lo2) {
        hi = *(vu16 *)0x048080fa;
    }
    return (hi << 12) | (lo2 >> 4);
}

static inline void AddRssiToPool(u32 v)
{
    u16 *p = (u16 *)0x02ffff98;
    v ^= (u32)*p << 1;
    *p = (u16)(v ^ (v >> 16));
}

static inline void AutoDeAuth(u32 bitmap, u32 reason)
{
    WMRequestSlot *slot = WMSP_GetInternalRequestBuf();
    int ok;
    if (slot == NULL) {
        ok = 0;
    } else {
        slot->apiid = 0x25;
        slot->arg[0] = bitmap;
        slot->arg[1] = reason;
        ok = FUN_037c9e90(&wmspW.requestQ, slot, 0);
    }
    if (ok == 0) {
        IndicateR(8, 0x16, 0x25);
    }
}

static inline void UpdateMinRssi(WlInd *msg, u16 *buf)
{
    WMStatus *status = wmspW.status;
    int i;
    u32 min = status->minRssi;
    u8 *p;
    u32 rssi;
    if (buf[0] == 0) {
        if (MH(20) >= 1) {
            p = MP(26);
            for (i = 0; i < MH(20); i++) {
                rssi = WMSP_GetRssi8(p[MH(22) * i + 3]);
                if (rssi < min) {
                    min = rssi;
                }
            }
            status->minRssi = min;
        }
    }
}

void WMSP_IndicateThread(void)
{
    u16 idx;
    u32 v;
    u32 enabled5;
    WMConnectCb *cb4;
    BOOL acked;
    WlInd *recv;
    WMMPCb *cb8;
    u32 size;
    BOOL timeout;
    u16 wasEmpty;
    u16 *entry;
    WMSPWork *w;
    BOOL polled;
    u16 sent;
    u16 *buf3;
    u8 *buf;
    u8 mac[6];
    WMParentCb *cb3;
    BOOL next;
    u32 size2;
    u16 *buf2;
    u16 code;
    WMParentCb *cb5;
    int ok;
    int ok3;
    BOOL waiting;
    u32 enabled3;
    int result;
    WMInd *cb6;
    WMMPCb *cb7;
    u32 polled2;
    WMRequestSlot *slot;
    WlInd *msg;
    u32 low;
    u32 enabled4;
    u16 aid3;
    WMConnectCb *cb2;
    BOOL both;
    int ok2;
    WMRequestSlot *slot3;
    WMStatus *status;
    u32 group;
    u32 enabled2;
    int i;
    u16 aid;
    u32 enabled6;
    u16 len;
    u16 polled3;
    int n;
    u16 fc;
    u32 enabled7;
    WMParentCb *cb;
    u32 rssi;
    u32 param;
    OSTick last;
    BOOL more;
    u16 aid2;
    BOOL wasMp;
    u32 enabled;
    WMRequestSlot *slot2;
    w = &wmspW;
    for (;;) {
        FUN_037c9f1c(&w->wlIndicationQ, &recv, 1);
        msg = recv;
        if (msg == NULL) {
            FUN_037c9920();
            break;
        }
        group = (u16)(msg->code & 0xff00);
        low = msg->code & 0xff;
        if ((group == 0 || group == 0x100) && (low & 0x80)) {
            if (wmspW.wm7buf == NULL) {
                continue;
            }
            status = wmspW.status;
            if (status->state == WM_STATE_STOP) {
                continue;
            }
            switch (MH(12)) {
            case 0x84:
                Indicate(0, 0x13);
                break;
            case 0x85:
                if (status->state == WM_STATE_PARENT || status->state == WM_STATE_MP_PARENT) {
                    FUN_037cb8b4(MP(16), mac, 6);
                    aid = 0;
                    for (i = 0; i < 15; i++) {
                        enabled = FUN_037cb520();
                        if (status->child_bitmap & (1 << (i + 1))) {
                            if (mac[0] == status->childMacAddress[i][0] && mac[1] == status->childMacAddress[i][1] && mac[2] == status->childMacAddress[i][2] && mac[3] == status->childMacAddress[i][3] && mac[4] == status->childMacAddress[i][4] && mac[5] == status->childMacAddress[i][5]) {
                                aid = i + 1;
                                status->child_bitmap &= ~(1 << aid);
                                status->mp_readyBitmap &= ~(1 << aid);
                                status->mp_lastRecvTick[aid] = 0;
                                FUN_037cb820(status->childMacAddress[i], 0, 6);
                                FUN_037cb534(enabled);
                                break;
                            }
                        }
                        FUN_037cb534(enabled);
                    }
                    if (aid != 0) {
                        cb = FUN_037d14bc();
                        cb->apiid = 8;
                        cb->errcode = 0;
                        cb->state = 9;
                        cb->reason = MH(22);
                        cb->aid = aid;
                        FUN_037cb8b4(MP(16), cb->mac, 6);
                        cb->parentSize = status->mp_parentSize;
                        cb->childSize = status->mp_childSize;
                        FUN_037d1464(cb);
                        if (status->mp_flag == 1) {
                            WMSP_CleanSendQueue(1 << aid);
                        }
                    }
                } else {
                    wasMp = FALSE;
                    enabled2 = FUN_037cb520();
                    if (status->child_bitmap == 0) {
                        FUN_037cb534(enabled2);
                        break;
                    }
                    if (status->mp_flag == 1) {
                        status->mp_flag = 0;
                        wasMp = TRUE;
                        WMSP_CancelVAlarm();
                        WMSP_SetThreadPriorityLow();
                    }
                    status->child_bitmap = 0;
                    status->mp_readyBitmap = 0;
                    status->ks_flag = 0;
                    status->dcf_flag = 0;
                    status->VSyncFlag = 0;
                    status->wep_flag = 0;
                    status->wepMode = 0;
                    FUN_037cb820(status->wepKey, 0, sizeof(status->wepKey));
                    WMSP_ResetSizeVars();
                    status->beaconIndicateFlag = 0;
                    status->state = WM_STATE_CLASS1;
                    FUN_037cb534(enabled2);
                    cb2 = FUN_037d14bc();
                    cb2->apiid = 12;
                    cb2->errcode = 0;
                    cb2->state = 9;
                    cb2->reason = MH(22);
                    cb2->aid = status->aid;
                    FUN_037cb8b4(status->parentMacAddress, cb2->mac, 6);
                    cb2->parentSize = status->mp_parentSize;
                    cb2->childSize = status->mp_childSize;
                    FUN_037d1464(cb2);
                    if (wasMp) {
                        WMSP_CleanSendQueue(1);
                    }
                }
                break;
            case 0x86: {
                aid2 = MH(22);
                if (aid2 != 0 && aid2 < 16) {
                    if (status->pparam.entryFlag == 0) {
                        slot = WMSP_GetInternalRequestBuf();
                        if (slot != NULL) {
                            slot->apiid = 0x22;
                            FUN_037cb8b4(MP(16), &slot->arg[0], 6);
                            ok = FUN_037c9e90(&wmspW.requestQ, slot, 0);
                        } else {
                            ok = 0;
                        }
                        if (ok == 0) {
                            IndicateR(8, 0x16, 0x22);
                        }
                    } else {
                        enabled3 = FUN_037cb520();
                        status->child_bitmap |= 1 << aid2;
                        status->mp_readyBitmap &= ~(1 << aid2);
                        status->mp_lastRecvTick[aid2] = FUN_037caa3c() | 1;
                        FUN_037cb8b4(MP(16), status->childMacAddress[aid2 - 1], 6);
                        FUN_037cb534(enabled3);
                        FUN_037cb774(1, status->portSeqNo[aid2], 16);
                        cb3 = FUN_037d14bc();
                        cb3->apiid = 8;
                        cb3->errcode = 0;
                        cb3->state = 7;
                        FUN_037cb8b4(MP(16), cb3->mac, 6);
                        cb3->aid = aid2;
                        FUN_037cb78c(MP(34), cb3->ssid, 24);
                        cb3->parentSize = status->mp_parentSize;
                        cb3->childSize = status->mp_childSize;
                        FUN_037d1464(cb3);
                    }
                }
                break;
            }
            case 0x87:
                Indicate(0, 0x12);
                break;
            case 0x88:
                Indicate(0, 0x11);
                break;
            case 0x89:
                break;
            case 0x8a:
                break;
            case 0x8b:
                if (status->beaconIndicateFlag != 0) {
                    cb4 = FUN_037d14bc();
                    cb4->apiid = 12;
                    cb4->errcode = 0;
                    cb4->state = 8;
                    FUN_037d1464(cb4);
                }
                break;
            case 0x8c:
                if (status->beaconIndicateFlag != 0) {
                    cb5 = FUN_037d14bc();
                    cb5->apiid = 8;
                    cb5->errcode = 0;
                    cb5->state = 2;
                    FUN_037d1464(cb5);
                }
                break;
            case 0x8d: {
                AddRssiToPool(WMSP_GetRssi8(MB(31)));
                if (status->state == WM_STATE_CHILD || status->state == WM_STATE_MP_CHILD) {
                    if (status->curr_tgid != MH(68)) {
                        AutoDeAuth(1, 0x8002);

                    } else if (wmspW.status->beaconIndicateFlag != 0) {
                        cb6 = FUN_037d14bc();
                        cb6->apiid = 0x80;
                        cb6->errcode = 0;
                        cb6->state = 0x10;
                        cb6->reason = MH(68);
                        cb6->v8 = status->state;
                        cb6->va = MH(22);
                        if (cb6->va <= 0x80) {
                            FUN_037cb78c(MP(60), cb6->data, (cb6->va + 1) & ~1);
                        }
                        FUN_037d1464(cb6);
                    }
                }
                break;
            }
            case 0x180:
                if (status->dcf_flag) {
                    WlRssi_Push(WMSP_GetRssi8(MB(31)));
                    status->linkLevel = WlRssi_GetAverage();
                    if (WMSP_IsOwnMacAddress(MP(46)) != 1 && MH(22) <= 0x5e4) {
                        status->dcf_recvBufSel ^= 1;
                        buf = status->dcf_recvBuf[status->dcf_recvBufSel];
                        FUN_037cb8b4(MP(16), buf, (MH(22) + 45) & ~1);
                        FUN_037cb8b4(MP(40), buf + 24, 6);
                        FUN_037cb8b4(MP(46), buf + 30, 6);
                        {
                            cb7 = FUN_037d14bc();
                            cb7->apiid = 0x11;
                            cb7->errcode = 0;
                            cb7->state = 15;
                            cb7->buf = buf;
                            FUN_037d1464(cb7);
                        }
                    }
                }
                break;
            case 0x182: {
                rssi = WMSP_GetRssi8(MB(31));
                if (status->minRssi > rssi) {
                    status->minRssi = rssi;
                }
                if (status->mp_flag) {
                    if (status->mp_vsyncFlag == 1) {
                        status->mp_vsyncFlag = 0;
                    }
                    wasEmpty = status->mp_bufferEmptyFlag;
                    status->mp_recvBufSel ^= 1;
                    buf2 = status->mp_recvBuf[status->mp_recvBufSel];
                    size = MH(22) + 48;
                    if (status->mp_recvBufSize < size) {
                        size = status->mp_recvBufSize;
                    }
                    FUN_037cb8b4(MP(16), buf2, size);
                    enabled4 = FUN_037cb520();
                    waiting = FALSE;
                    if (status->mp_waitAckFlag == 1) {
                        waiting = TRUE;
                        FUN_037cade0(&G_038071d8);
                    }
                    status->mp_waitAckFlag = 1;
                    status->mp_ackTime = buf2[5];
                    fc = MH(24);
                    polled = (fc & 0x2000) ? TRUE : FALSE;
                    status->mp_isPolledFlag = polled;
                    FUN_037cacfc(&G_038071d8, (u64)(((u16)(buf2[5] - buf2[6]) + 128) * 16) * 33514u / 64 / 1024, FUN_02302e54, 0);
                    more = (fc & 0x2800) == 0x2800 ? TRUE : FALSE;
                    both = (fc & 0x6000) == 0x6000 ? TRUE : FALSE;
                    if (both) {
                        status->mp_setDataFlag = 0;
                    }
                    status->mp_bufferEmptyFlag = more ? TRUE : FALSE;
                    status->mp_sentDataFlag = both ? TRUE : FALSE;
                    if (polled) {
                        n = (buf2[22] - 102) / 4 - 32;
                        if (n >= 0) {
                            if (n > 512) {
                                n = 512;
                            }
                            if (n != status->mp_childSize) {
                                WMSP_SetChildSize(n);
                            }
                        }
                    }
                    FUN_037cb534(enabled4);
                    if (waiting) {
                        if (wasEmpty == 1) {
                            WMSP_FlushSendQueue(waiting, 0);
                        }
                        MpReply(9, 13, NULL);
                    }
                    if (!polled) {
                        if (buf2[3] >= 2) {
                            status->mp_vsyncOrderedFlag = (buf2[24] & 0x8000) ? TRUE : FALSE;
                        }
                    } else {
                        FUN_037cb8b4(MP(40), (u8 *)buf2 + 24, 6);
                        FUN_037cb8b4(MP(46), (u8 *)buf2 + 30, 6);
                        if (buf2[3] >= 2) {
                            buf2[3] -= 2;
                            status->mp_vsyncOrderedFlag = (buf2[24] & 0x8000) ? TRUE : FALSE;
                            MpReply(0, 12, buf2);
                            if (buf2[3] != 0) {
                                WMSP_ParsePortPacket(0, buf2[24], buf2 + 25, buf2[3], buf2);
                            }
                        } else {
                            buf2[3] = 0;
                            status->mp_vsyncOrderedFlag = 0;
                            MpReply(14, 12, buf2);
                        }
                        if (status->mp_lifeTimeTick != 0) {
                            status->mp_lastRecvTick[0] = FUN_037caa3c() | 1;
                        }
                    }
                }
                break;
            }
            case 0x184: {
                BOOL failed; OSTick tick;
                failed = FALSE;
                if (status->mp_flag) {
                    if (MH(18) != 0 || (status->mp_resumeFlag == 1 && MH(16) != 0)) {
                        WMSP_RequestResumeMP();
                    } else {
                        if (status->mp_resumeFlag != 0) {
                            status->mp_resumeFlag = 0;
                        }
                        buf3 = status->mp_recvBuf[status->mp_recvBufSel];
                        size2 = MH(22) * MH(20) + 10;
                        if (status->mp_recvBufSize < size2) {
                            size2 = status->mp_recvBufSize;
                        }
                        FUN_037cb8b4(MP(16), buf3, size2);
                        UpdateMinRssi(msg, buf3);
                        tick = FUN_037caa3c() | 1;
                        polled2 = buf3[0];
                        entry = buf3 + 5;
                        for (idx = 0; idx < buf3[2]; idx++, entry = (u16 *)((u8 *)entry + buf3[3])) {
                            aid3 = entry[2];
                            len = entry[0];
                            if (aid3 >= 1 && aid3 <= 15) {
                                if (len >= 2 && len != 0xffff) {
                                    len -= 2;
                                    entry[0] = len;
                                    status->mp_readyBitmap |= 1 << aid3;
                                    status->mp_lastRecvTick[aid3] = tick;
                                    if (len != 0) {
                                        WMSP_ParsePortPacket(aid3, entry[4], entry + 5, len, buf3);
                                    }
                                } else if (len == 0) {
                                    last = status->mp_lastRecvTick[aid3];
                                    polled2 |= 1 << aid3;
                                    if (status->mp_lifeTimeTick != 0 && last != 0 && tick - last > status->mp_lifeTimeTick) {
                                        slot2 = WMSP_GetInternalRequestBuf();
                                        status->mp_lastRecvTick[aid3] = 0;
                                        if (slot2 != NULL) {
                                            slot2->apiid = 0x25;
                                            slot2->arg[0] = 1 << aid3;
                                            slot2->arg[1] = 0x8001;
                                            ok2 = FUN_037c9e90(&wmspW.requestQ, slot2, 0);
                                        } else {
                                            ok2 = 0;
                                        }
                                        if (ok2 == 0) {
                                            IndicateR(8, 0x16, 0x25);
                                        }
                                    }
                                }
                            }
                        }
                        WMSP_FlushSendQueue(0, polled2);
                        if (buf3[0] != 0) {
                            failed = TRUE;
                        }
                        MpReply(0, 11, buf3);
                        status->mp_recvBufSel ^= 1;
                        enabled5 = FUN_037cb520();
                        if (!failed) {
                            status->mp_count--;
                        }
                        if (status->mp_limitCount > 0) {
                            status->mp_limitCount--;
                        }
                        next = (status->mp_count > 0 && status->mp_limitCount > 0) ? TRUE : FALSE;
                        FUN_037cb534(enabled5);
                        if (next) {
                            param = failed == TRUE ? MH(16) : 0xffff;
                            if (status->mp_parentInterval != 0) {
                                FUN_037cade0(&G_03807204);
                                FUN_037cacfc(&G_03807204, status->mp_parentIntervalTick, FUN_02302dc0, (void *)param);
                            } else {
                                WMSP_PostKickMPParent(param);
                            }
                        }
                    }
                }
                break;
            }
            case 0x185: {
                result = 0;
                if (status->mp_flag) {
                    if (MH(14) == 0) {
                        timeout = TRUE;
                        if ((s16)(MpCounter() - status->mp_ackTime) <= 0) {
                            break;
                        }
                    } else {
                        timeout = FALSE;
                    }
                    enabled6 = FUN_037cb520();
                    if (status->mp_waitAckFlag == 0) {
                        FUN_037cb534(enabled6);
                        break;
                    }
                    status->mp_waitAckFlag = 0;
                    polled3 = status->mp_isPolledFlag;
                    FUN_037cade0(&G_038071d8);
                    FUN_037cb534(enabled6);
                    sent = status->mp_sentDataFlag;
                    acked = TRUE;
                    if (sent != 0 && (timeout || !(MH(62) & (1 << status->aid)))) {
                        acked = FALSE;
                    }
                    if (sent != 0) {
                        status->mp_sentDataFlag = 0;
                    }
                    if (status->mp_bufferEmptyFlag != 0) {
                        status->mp_bufferEmptyFlag = 0;
                        result = WMSP_FlushSendQueue(timeout, acked ? 1 : 0);
                    }
                    if (!polled3) {
                        break;
                    }
                    cb8 = FUN_037d14bc();
                    cb8->apiid = 14;
                    if (timeout) {
                        cb8->errcode = 9;
                    } else if (MH(62) & (1 << status->aid)) {
                        cb8->errcode = 15;
                    } else {
                        cb8->errcode = 0;
                    }
                    cb8->state = 13;
                    cb8->buf = NULL;
                    if (!timeout) {
                        cb8->timeStamp = MH(28);
                        cb8->rate = MH(30);
                        FUN_037cb8b4(MP(40), cb8->dst, 6);
                        FUN_037cb8b4(MP(46), cb8->src, 6);
                        cb8->v1c = MH(58);
                        cb8->v1e = MH(60);
                        cb8->v20 = MH(62);
                    }
                    FUN_037d1464(cb8);
                    if (polled3) {
                        if (result == 1 || status->mp_vsyncOrderedFlag == 0) {
                            if (status->mp_childInterval != 0) {
                                FUN_037cade0(&G_03807204);
                                FUN_037cacfc(&G_03807204, status->mp_childIntervalTick, FUN_02302eec, 0);
                            } else {
                                WMSP_RequestKickMPChild();
                            }
                        } else {
                            status->mp_vsyncOrderedFlag = 0;
                            status->mp_vsyncFlag = 1;
                            status->mp_newFrameFlag = 0;
                        }
                    }
                }
                break;
            }
            case 0x186:
                if (status->mp_current_ignoreFatalErrorMode == 1 && MH(16) == 0x20) {
                    enabled7 = FUN_037cb520();
                    FUN_037cade0(&G_038071d8);
                    status->mp_waitAckFlag = 0;
                    FUN_037cb534(enabled7);
                    status->mp_setDataFlag = 0;
                    WMSP_FlushSendQueue(1, 0);
                    IndicateR(0, 0x17, 1);
                } else {
                    slot3 = WMSP_GetInternalRequestBuf();
                    if (slot3 == NULL) {
                        ok3 = 0;
                    } else {
                        slot3->apiid = 0x25;
                        slot3->arg[1] = 0x8003;
                        if (status->state == WM_STATE_MP_PARENT || status->state == WM_STATE_PARENT) {
                            slot3->arg[0] = 0x7ffe;
                        } else if (status->state == WM_STATE_MP_CHILD || status->state == WM_STATE_CHILD) {
                            slot3->arg[0] = 1;
                        }
                        ok3 = FUN_037c9e90(&wmspW.requestQ, slot3, 0);
                    }
                    if (ok3 == 0) {
                        IndicateR(8, 0x16, 0x25);
                    }
                }
                break;
            }
            WMSP_FreeIndication(msg);
        } else {
            FUN_037c9e90(&w->wlConfirmQ, msg, 1);
        }
    }
}
#pragma pop

void WMSP_FreeIndication(void *msg)
{
    u32 state = FUN_037cb520();
    FUN_037ca570(wmspW.arenaId, wmspW.heapHandle, msg);
    FUN_037cb534(state);
}

int WMSP_GetRssi8(int a) {
    int v = a >> 2;
    if ((a & 2) == 0) v += 0x19;
    return v & 0xff;
}

void WMSP_RequestResumeMP(void)
{
    WMStatus *status = wmspW.status;
    WMRequestSlot *req = WMSP_GetInternalRequestBuf();
    int r;
    if (req != NULL) {
        req->apiid = 0x2d;
        req->arg[0] = status->mp_prevPollBitmap;
        r = FUN_037c9e90(&wmspW.requestQ, req, 0);
    } else {
        r = 0;
    }
    if (r != 0) {
        status->mp_resumeFlag = 1;
        return;
    }
    u16 *ind = FUN_037d14bc();
    ind[0] = 0x80;
    ind[1] = 8;
    ind[2] = 0x16;
    ind[3] = 0x2d;
    FUN_037d1464(ind);
}

extern void FUN_02302dd4(int);

void WMSP_RequestKickMPParent(int a0)
{
    FUN_02302dd4((u16)a0);
}

void WMSP_PostKickMPParent(int param)
{
    WMRequestSlot *req = WMSP_GetInternalRequestBuf();
    WMSPWork *w = &wmspW;
    int r;
    if (req != NULL) {
        req->apiid = 0x2b;
        req->arg[0] = param;
        r = FUN_037c9e90(&w->requestQ, req, 0);
    } else {
        r = 0;
    }
    if (r == 0) {
        if (w->wm7buf != NULL) {
            u16 *ind = FUN_037d14bc();
            ind[0] = 0x80;
            ind[1] = 8;
            ind[2] = 0x16;
            ind[3] = 0x2b;
            FUN_037d1464(ind);
        }
    }
}

void WMSP_OnMPAckTimeout(void)
{
    WMSPWork *w = &wmspW;
    WlRequest *msg = FUN_037ca460(wmspW.arenaId, wmspW.heapHandle, 0x40);

    msg->code = 0x185;
    msg->length = 0;
    if (FUN_037c9e90(&wmspW.wlIndicationQ, msg, 0) == 0) {
        WMSP_FreeIndication(msg);
        if (w->wm7buf != NULL) {
            u16 *ind = FUN_037d14bc();
            ind[0] = 0x80;
            ind[1] = 8;
            ind[2] = 0x16;
            ind[3] = 0x80;
            FUN_037d1464(ind);
        }
    }
}

void WMSP_RequestKickMPChild(void)
{
    WMRequestSlot *req = WMSP_GetInternalRequestBuf();
    WMStatus *status = wmspW.status;
    status->mp_vsyncOrderedFlag = 0;
    status->mp_vsyncFlag = 0;
    WMSPWork *w = &wmspW;
    status->mp_newFrameFlag = 0;
    int r;
    if (req != NULL) {
        req->apiid = 0x2c;
        r = FUN_037c9e90(&w->requestQ, req, 0);
    } else {
        r = 0;
    }
    if (r == 0) {
        if (w->wm7buf != NULL) {
            u16 *ind = FUN_037d14bc();
            ind[0] = 0x80;
            ind[1] = 8;
            ind[2] = 0x16;
            ind[3] = 0x2c;
            FUN_037d1464(ind);
        }
    }
}

// Creates the two wm_sp alarms (OS_CreateAlarm on the OSAlarms at 0x03807204
// and 0x038071d8).
void WMSP_InitAlarm(void)
{
    FUN_037cabc0(&G_03807204);
    FUN_037cabc0(&G_038071d8);
}
