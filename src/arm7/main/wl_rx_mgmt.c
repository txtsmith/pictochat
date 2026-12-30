// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/wl_mac_regs.h"
#include "include/os_wram_arm7.h"

#define WL_COUNTER(w, off) (*(u32 *)((u8 *)(w) + (off)))
#define WL_SHARED_STAMP (*(volatile u16 *)0x0380fff0)

extern void WlHw_SetPowerState(int a);
extern u16 WlHw_SetChannel(u16 channel, int fromCache);
extern int WlWork_AllocStation(void *mac);
extern void WlWork_SetStation0a(u16 idx, u16 v);
extern void WlWork_SetStationRateSet(int idx, u16 v);
extern void WlWork_ResetStationTimeout(int idx);
extern void WlMem_CopyMac(void *dst, const void *src);
extern u8 WlMem_ReadByte(const void *p);
extern u64 FUN_037c875c(u64 a, u64 b); // _ll_udiv
extern int WlInd_PostBeaconRecv(void *frame);
extern void WlTx_SendPsPoll(void);
extern void WlParam_SetActiveZone(u16 a, int b);
extern void WlParam_SetDtimPeriod(u16 a);
extern void WlParam_SetBeaconPeriod(u16 a);
typedef struct WlFrameCtrlBits { u16 version : 2; u16 type : 2; u16 subtype : 4; u16 toDs : 1; u16 fromDs : 1; u16 moreFrag : 1; u16 retry : 1; u16 powerMgt : 1; u16 moreData : 1; u16 wep : 1; u16 order : 1; } WlFrameCtrlBits;
typedef union WlFrameCtrl { u16 raw; WlFrameCtrlBits bits; } WlFrameCtrl;

typedef struct WlRxFrame {
    u16 code; u16 aid; u16 unk_04; u16 length; u16 rate; u16 unk_0a; u16 unk_0c; u16 unk_0e; u16 macLen; u16 rssi;
    WlFrameCtrl frameCtrl; u16 duration; u16 addr1[3]; u16 addr2[3]; u16 addr3[3]; u16 seq; u16 body[1];
} WlRxFrame;

typedef struct WlElements {
    u8 *body; u16 rate; u16 capability; u16 length; u16 match; u16 found; u16 unk_0e; u16 unk_10; u16 channel; u16 basicRates; u16 allRates;
    u16 otherCount; u16 otherLength; u8 *ssid; u8 *cfParams; u8 *tim; u8 *gameInfo;
} WlElements;

// WlRx_ProcessMgmt is built with always_inline for its helpers; these stay calls.
__declspec(noinline) void WlRx_HandleBeacon(WlRxFrame *frame);
__declspec(noinline) void WlRx_HandleDisassoc(WlRxFrame *frame);
__declspec(noinline) void WlRx_HandleAssocReq(WlRxFrame *frame);
__declspec(noinline) void WlRx_HandleProbeReq(WlRxFrame *frame);
__declspec(noinline) void WlRx_HandleProbeRes(WlRxFrame *frame, WlElements *el);
__declspec(noinline) void WlRx_HandleAuth(WlRxFrame *frame);
__declspec(noinline) void WlRx_HandleDeauth(WlRxFrame *frame);
__declspec(noinline) void WlIe_ParseElements(WlElements *el);

typedef struct WlScanReq { u8 unk_00[0x10]; u16 bssid[3]; u16 algorithm; u8 unk_18[0x20]; u16 active; u8 unk_3a[0x10]; u16 channel; u16 bssidCount; u16 bssids[1][3]; } WlScanReq;
typedef struct WlCurTask { u16 code; u16 unk_02; u16 result; u16 reason; u8 unk_08[0x10]; WlScanReq *req; u16 *reply; } WlCurTask;
extern void WlBss_Store(u16 channel, WlRxFrame *frame, u8 *ssid);
typedef union WlTsf { u64 v; u32 w[2]; u16 h[4]; } WlTsf;

#pragma push
#pragma opt_lifetimes off
void WlRx_HandleBeacon(WlRxFrame *frame)
{
    WlWork *w;
    WlMacState *mac;
    WlCurTask *cur;
    WlMacCfg *cfg;
    WlBufMan *buf;
    int aid;
    u32 length;
    WlElements el;
    u64 t;
    WlTsf a;
    WlTsf b;
    u64 period;
    u32 irq;
    u32 us;
    u32 n;
    u32 count;
    u32 bit;
    u32 last;
    u32 first;
    w = WL_WORK;
    mac = &w->mac;
    cur = ((WlCurTask *)((u8 *)(w) + 0x404));
    cfg = &w->cfg;
    buf = &w->buf;
    WL_COUNTER(w, 0x570)++;
    aid = WlWork_AllocStation(frame->addr2);
    frame->aid = aid;
    if (aid == 0xff) {
        return;
    }
    WlWork_SetStation0a((u16)aid, frame->rssi);
    length = frame->length;
    if (length <= 12) {
        return;
    }
    FUN_037cb7a8(0, &el, sizeof(el));
    el.body = (u8 *)&frame->body[6];
    el.length = length - 12;
    el.match = 2;
    if (mac->ssidLength == 0) {
        el.match |= 1;
    }
    el.found = 0x38;
    el.rate = frame->rate;
    el.capability = frame->body[5];
    WlIe_ParseElements(&el);
    if (el.cfParams && (frame->duration & 0x8000)) {
        WL_MAC_REG(0x10c) = WlMem_ReadByte(el.cfParams + 6) + (WlMem_ReadByte(el.cfParams + 7) << 8);
    }
    if (cur->code == 0x13 && cur->req->active == 1) {
        if ((el.match & 9) == 9) {
            WlRx_HandleProbeRes(frame, &el);
        }
    } else if (el.match & 8) {
        if (cur->code == 0x21) {
            WlWork_CancelAlarm();
            if ((el.match & 0x30) != 0x30) {
                cur->result = 12;
                cur->reason = 10;
            } else if (frame->body[4] > 1000) {
                cur->result = 12;
                cur->reason = 1;
            } else {
                cur->result = 0;
                if ((el.found & 2) && !(el.match & 2)) {
                    WlHw_SetChannel(el.channel, 0);
                }
                WlWork_SetStationRateSet(aid, el.allRates);
                if (mac->mode == 2) {
                    if (el.gameInfo) {
                        WlParam_SetActiveZone(WlMem_ReadByte(el.gameInfo + 6) + (WlMem_ReadByte(el.gameInfo + 7) << 8), 1);
                        WL_SHARED_STAMP = WlMem_ReadByte(el.gameInfo + 8) + (WlMem_ReadByte(el.gameInfo + 9) << 8);
                    } else {
                        WlParam_SetActiveZone(0xffff, 1);
                        WL_SHARED_STAMP = 0;
                    }
                }
                WlParam_SetDtimPeriod(WlMem_ReadByte(el.tim + 3));
                mac->dtimCount = WlMem_ReadByte(el.tim + 2);
                WlParam_SetBeaconPeriod(frame->body[4]);
                mac->unk_12 = 1;
                mac->unk_1a = 1;
                if (mac->mode == 2) {
                    W_POWER_048 = 3;
                }
                W_POWER_TX |= 1;
            }
            WlMem_CopyMac(cur->reply + 4, frame->addr2);
            cur->code = 0x25;
            FUN_037c5628(2, 1);
        }
        switch (mac->mode) {
        case 2:
            if (el.gameInfo) {
                WlParam_SetActiveZone(WlMem_ReadByte(el.gameInfo + 6) + (WlMem_ReadByte(el.gameInfo + 7) << 8), 0);
                WL_SHARED_STAMP = WlMem_ReadByte(el.gameInfo + 8) + (WlMem_ReadByte(el.gameInfo + 9) << 8);
                *(u16 *)((u8 *)mac + 0xa0) = WlMem_ReadByte(el.gameInfo + 1) - 8;
                if (*(u16 *)((u8 *)mac + 0xa0)) {
                    if ((u32)el.gameInfo & 1) {
                        FUN_037cb78c(el.gameInfo + 9, *(void **)((u8 *)mac + 0x9c), *(u16 *)((u8 *)mac + 0xa0) + 2);
                        *(u16 *)((u8 *)mac + 0xa2) = 1;
                    } else {
                        FUN_037cb78c(el.gameInfo + 10, *(void **)((u8 *)mac + 0x9c), *(u16 *)((u8 *)mac + 0xa0) + 1);
                        *(u16 *)((u8 *)mac + 0xa2) = 0;
                    }
                }
            }
        case 3:
            mac->unk_80 = 0;
            WlWork_ResetStationTimeout(aid);
            t = *(u64 *)frame->body;
            period = (u32)(mac->beaconPeriod << 10);
            t = FUN_037c875c(t, period); t++; t = t * period;
            { u16 *p = (u16 *)&t;             W_US_COMPARE3 = p[3];
            W_US_COMPARE2 = p[2];
            W_US_COMPARE1 = p[1];
            W_US_COMPARE0 = p[0] | 1;
 }
            if (mac->mode == 2 && mac->unk_1a) {
                t -= period;
                irq = FUN_037cb520();
                a.h[0] = W_US_COUNT0;
                a.h[1] = W_US_COUNT1;
                a.h[2] = W_US_COUNT2;
                a.h[3] = W_US_COUNT3;
                b.h[0] = W_US_COUNT0;
                b.h[1] = W_US_COUNT1;
                b.h[2] = W_US_COUNT2;
                b.h[3] = W_US_COUNT3;
                FUN_037cb534(irq);
                if (a.h[0] < b.h[0]) {
                    us = (a.v - t) >> 10;
                } else {
                    us = (b.v - t) >> 10;
                }
                if (us < cfg->beaconAdjust) {
                    W_POST_BEACON = cfg->beaconAdjust - us;
                } else {
                    W_POST_BEACON = 0;
                }
            }
            if (mac->state == 0x40 && el.tim && mac->powerMgtMode == 1) {
                count = WlMem_ReadByte(el.tim + 2);
                if (mac->dtimCount != count) {
                    mac->dtimCount = count;
                }
                mac->unk_8e = 0;
                if (count == 0 && (WlMem_ReadByte(el.tim + 4) & 1)) {
                    mac->unk_8e |= 1;
                }
                first = WlMem_ReadByte(el.tim + 4) & 0xfe;
                bit = first * 8;
                last = first + WlMem_ReadByte(el.tim + 1) - 3;
                if (bit <= mac->aid && mac->aid <= last * 8) {
                    n = mac->aid - bit;
                    if (WlMem_ReadByte(el.tim + 5 + (n >> 3)) & (1 << (n & 7))) {
                        mac->unk_8e |= 2;
                        WlTx_SendPsPoll();
                    }
                }
                if (buf->txList[0].count == 0 && buf->txList[1].count == 0 && mac->unk_8e == 0) {
                    WlHw_SetPowerState(1);
                }
            }
            break;
        }
        if (cfg->beaconSendRecvInd) {
            WlInd_PostBeaconRecv(frame);
        }
    }
    if (el.ssid) {
        WlBss_Store(el.channel, frame, el.ssid);
    }
}
#pragma pop

typedef union WlCapability { u16 raw; struct { u16 ess : 1; u16 ibss : 1; u16 cfPollable : 1; u16 cfPollReq : 1; u16 privacy : 1; u16 shortPreamble : 1; u16 rest : 10; } bits; } WlCapability;

extern u16 WlWork_GetStationState(int idx);
extern int WlMem_IsSameMac(const void *a, const void *b);
extern int WlInd_PostDisassoc(void *mac, u16 arg);
extern int WlInd_PostDeauth(void *mac, u16 arg);
extern u16 *WlTx_BuildDeauth(void *dest, u16 reason, int check);
extern u16 *WlTx_BuildDisassoc(void *dest, u16 reason);
extern void WlTx_CancelAid(int aid);
extern void WlTx_SendMgmt(void *frame);
extern void WlWork_DropLink(void);
extern void WlWork_SetStationState(u16 aid, int state);

void WlRx_HandleDisassoc(WlRxFrame *frame)
{
    WlMacState *mac = &WL_WORK->mac;
    u32 aid = frame->aid;
    u32 state;
    void *deauth;

    switch (mac->mode) {
    case 1:
        state = WlWork_GetStationState(aid);
        if (state == 0x40) {
            WlWork_SetStationState(aid, 0x30);
            WlInd_PostDisassoc(frame->addr2, frame->body[0]);
            WlTx_CancelAid(aid);
            break;
        }
        if (state == 0x30) {
            deauth = WlTx_BuildDisassoc(frame->addr2, 7);
        } else {
            deauth = WlTx_BuildDeauth(frame->addr2, 7, 1);
        }
        if (deauth) {
            WlTx_SendMgmt(deauth);
        }
        break;
    case 2:
    case 3:
        if (mac->state == 0x40 && WlMem_IsSameMac(frame->addr2, mac->unk_82)) {
            FUN_037c62c0(0x30);
            WlWork_DropLink();
            WlInd_PostDisassoc(frame->addr2, frame->body[0]);
        }
        break;
    }
}

extern u16 WlWork_GetStationAid(int idx);
extern void WlWork_SetStation0c(int idx, u16 v);
extern u16 *WlTx_BuildAssocRes(int aid, u16 status, void *ssid);
extern int WlTx_IsMgmtQueued(void *mac, u16 type);

void WlRx_HandleAssocReq(WlRxFrame *frame)
{
    WlMacCfg *cfg = &WL_WORK->cfg;
    u32 length = frame->length;
    u16 aid;
    WlCapability *cap;
    WlElements el;
    u16 status;
    void *f;

    if (length <= 4) {
        return;
    }
    if (WL_WORK->mac.mode != 1) {
        return;
    }
    if (WlTx_IsMgmtQueued(frame->addr2, 0x10)) {
        return;
    }
    aid = frame->aid;
    if (aid == 0 || WlWork_GetStationState(aid) < 0x30) {
        if (!WlTx_IsMgmtQueued(frame->addr2, 0xc0)) {
            f = WlTx_BuildDeauth(frame->addr2, 6, 1);
            if (f) {
                WlTx_SendMgmt(f);
            }
        }
        return;
    }
    if (WlWork_GetStationState(aid) == 0x40) {
        WlWork_SetStationState(aid, 0x30);
        WlInd_PostDisassoc(frame->addr2, 1);
    } else if (WlWork_GetStationAid(aid)) {
        return;
    }
    FUN_037cb7a8(0, &el, sizeof(el));
    el.body = (u8 *)&frame->body[2];
    el.length = length - 4;
    WlIe_ParseElements(&el);
    cap = (WlCapability *)&frame->body[0];
    if ((cap->raw & 0xffc2) || !cap->bits.ess || (cfg->unk_18 == 0 && cap->bits.privacy == 1) || (cfg->unk_18 && !cap->bits.privacy)
        || (cfg->bit2 == 1 && !cap->bits.shortPreamble)) {
        status = 10;
    } else {
        WlWork_SetStation0c(aid, cap->raw);
        if (!(el.match & 1)) {
            status = 1;
        } else if (!(el.match & 4)) {
            status = 18;
        } else {
            WlWork_SetStationRateSet(aid, el.allRates);
            status = 0;
        }
    }
    f = WlTx_BuildAssocRes(aid, status, el.ssid);
    if (f) {
        WlTx_SendMgmt(f);
    }
}

extern void *WlTx_BuildProbeRes(void *mac);

// A probe request: answers it when the request asks for this network.
void WlRx_HandleProbeReq(WlRxFrame *frame)
{
    WlElements el;
    void *reply;

    if (WlTx_IsMgmtQueued(frame->addr2, 0x50)) {
        return;
    }
    if (!(frame->addr3[0] & 1) && !(frame->rate & 0x8000)) {
        return;
    }
    FUN_037cb7a8(0, &el, sizeof(el));
    el.body = (u8 *)frame->body;
    el.length = frame->length;
    if (!WL_WORK->cfg.resBcSsid) {
        el.found = 0x800;
    }
    WlIe_ParseElements(&el);
    if ((el.match & 1) == 1) {
        reply = WlTx_BuildProbeRes(frame->addr2);
        if (reply) {
            WlTx_SendMgmt(reply);
        }
    }
}

extern void WlMem_WriteByte(void *p, u8 v);
extern const u16 G_023165ec[];

#define CUR(w) ((WlCurTask *)((u8 *)(w) + 0x404))

typedef struct WlBssDesc {
    u16 length; u16 rssi; u16 bssid[3]; u16 ssidLength; u8 ssid[0x20]; u16 capability; u16 basicRates; u16 allRates; u16 beaconPeriod; u16 dtimPeriod;
    u16 channel; u16 cfpPeriod; u16 unk_3a; u16 gameInfoLength; u16 otherCount; u8 info[1];
} WlBssDesc;

typedef struct WlScanReply { u16 unk_00; u16 length; u16 result; u16 foundMap; u16 count; WlBssDesc desc[1]; } WlScanReply;

void WlRx_HandleProbeRes(WlRxFrame *frame, WlElements *el)
{
    WlCurTask *cur = CUR(WL_WORK);
    WlElements local;
    WlScanReply *reply;
    u32 i;
    WlBssDesc *d;
    u32 id;
    u8 *dst;
    u32 k;
    u16 *mac;
    u32 length;
    u8 *src;
    int n;

    if (cur->code != 0x13) {
        return;
    }
    reply = (WlScanReply *)cur->reply;
    mac = cur->req->bssids[0];
    for (i = 0; i < cur->req->bssidCount; mac += 3, i++) {
        if (WlMem_IsSameMac(mac, frame->addr3)) {
            reply->foundMap |= 1 << i;
            return;
        }
    }
    d = reply->desc;
    for (i = 0; i < reply->count; i++) {
        if (WlMem_IsSameMac(frame->addr3, d->bssid)) {
            return;
        }
        d = (WlBssDesc *)((u16 *)d + d->length);
    }
    FUN_037cb774(0, d, 0x40);
    length = frame->length;
    if (length <= 12) {
        return;
    }
    if (el == NULL) {
        FUN_037cb7a8(0, &local, sizeof(local));
        local.body = (u8 *)&frame->body[6];
        local.length = length - 12;
        local.match = 3;
        local.found = 0x38;
        local.rate = frame->rate;
        local.capability = frame->body[5];
        WlIe_ParseElements(&local);
        el = &local;
    }
    if (el->gameInfo) {
        d->gameInfoLength = WlMem_ReadByte(el->gameInfo + 1) - 8;
        d->length = (d->gameInfoLength + 65u) >> 1;
    } else {
        d->length = (el->otherLength + 65u) >> 1;
    }
    if ((el->match & 1) == 1 && CUR(WL_WORK)->result >= d->length) {
        d->capability = frame->body[5];
        WlMem_CopyMac(d->bssid, frame->addr3);
        d->beaconPeriod = frame->body[4];
        d->rssi = (u8)frame->rssi;
        if (el->gameInfo) {
            for (i = 0; i < d->gameInfoLength; i++) {
                WlMem_WriteByte(d->info + i, WlMem_ReadByte(el->gameInfo + 10 + i));
            }
        } else {
            d->otherCount = el->otherCount;
            if (el->otherCount) {
                src = (u8 *)&frame->body[6];
                dst = d->info;
                i = 0;
                while (i < el->otherCount) {
                    id = WlMem_ReadByte(src);
                    n = WlMem_ReadByte(src + 1);
                    if (id > 6 && src != el->gameInfo) {
                        for (id = 0; id < n + 2; id++) {
                            WlMem_WriteByte(dst, WlMem_ReadByte(src));
                            dst++;
                            src++;
                        }
                        i++;
                    } else {
                        src += n + 2;
                    }
                }
            }
        }
        if (el->ssid) {
            d->ssidLength = WlMem_ReadByte(el->ssid + 1);
            for (k = 0; k < d->ssidLength; k++) {
                WlMem_WriteByte(d->ssid + k, WlMem_ReadByte(el->ssid + 2 + k));
            }
        } else {
            d->ssidLength = 0;
            for (k = 0; k < 0x20; k++) {
                WlMem_WriteByte(d->ssid + k, 0);
            }
        }
        d->basicRates = el->basicRates;
        d->allRates = el->allRates;
        d->channel = el->channel;
        if (el->cfParams) {
            d->cfpPeriod = WlMem_ReadByte(el->cfParams + 3);
        }
        if (el->tim) {
            d->dtimPeriod = WlMem_ReadByte(el->tim + 3);
        }
        reply->length += d->length;
        reply->count++;
        cur->result -= d->length;
        if (cur->result < 0x20) {
            WlWork_CancelAlarm();
            cur->code = 0x15;
            FUN_037c5628(2, 0);
        }
    } else {
        WlMem_CopyMac(d->bssid, G_023165ec);
    }
}

#pragma push
#pragma opt_rotateloops off
#pragma thumb off
#pragma always_inline on

extern u16 WlWork_GetStation0e(int idx);
extern void WlWork_SetStation0e(int idx, u16 v);
extern void *WlTx_AllocMgmtFrame(void *dest, int size, int check);
extern void WlRand_SetSeed(u32 seed);
extern u16 WlRand_Next(void);

typedef struct WlTxAuth { u8 unk_00[0x14]; u16 frameCtrl; u8 unk_16[0x16]; u16 algorithm; u16 seq; u16 status; u8 id; u8 length; u16 text[1]; } WlTxAuth;

#define REG_W_WEP_CNT (*(vu16 *)0x04808032)
#define REG_W_RANDOM (*(vu16 *)0x04808044)
#define REG_W_TXREQ_READ (*(vu16 *)0x048080b0)
#define REG_W_RF_PINS (*(vu16 *)0x0480819c)

// The challenge text sent back must be what the random generator gave before.
static inline int CheckChallenge(u16 *element)
{
    u16 *p;
    u32 i;
    u32 n;
    p = element + 1;
    n = WlMem_ReadByte((u8 *)element + 1);
    for (i = 0; i < n >> 1; i++) {
        if (*p++ != WlRand_Next()) {
            return 0;
        }
    }
    if ((n & 1) && (*p & 0xff) != (WlRand_Next() & 0xff)) {
        return 0;
    }
    return 1;
}

// An authentication frame came in: open system (algorithm 0) or shared key (1), as parent or child.
void WlRx_HandleAuth(WlRxFrame *frame)
{
    WlMacState *mac = &WL_WORK->mac;
    u16 *p;
    WlTxAuth *tx;
    int reply;
    u16 pend;
    u16 seq;
    u16 seed;
    u32 aid;
    u16 status;
    u32 i;
    int ok;
    u32 n;
    WlCurTask *cur = (WlCurTask *)((u8 *)WL_WORK + 0x404);

    if (WL_WORK->features & 8) {
        WlTxState *t = &WL_WORK->tx;
        pend = REG_W_TXREQ_READ;
        if (!((pend & 1) && t->slot[0].active) && !((pend & 4) && t->slot[1].active)
            && !((pend & 8) && t->slot[2].active) && !(REG_W_RF_PINS & 1)) {
            REG_W_WEP_CNT = 0;
            REG_W_WEP_CNT = 0x8000;
            WL_WORK->rx.wepWatchTicks = 0;
        }
    }
    if (WlTx_IsMgmtQueued(frame->addr2, 0xb0)) {
        return;
    }
    aid = frame->aid;
    seq = frame->body[1] + 1;
    reply = 0;
    if (aid == 0) {
        status = 19;
        reply = 1;
    } else {
        if (mac->mode == 1) {
            if (WlWork_GetStationState(aid) > 0x20) {
                WlWork_SetStationState(aid, 0x20);
                WlInd_PostDeauth(frame->addr2, 1);
            }
            if ((frame->rate & 0x400) && WlWork_GetStation0e(aid)) {
                reply = 1;
                frame->body[0] = 1;
                status = 15;
                seq = 4;
                WlWork_SetStation0e(aid, 0);
                goto send;
            }
        }
        switch (frame->body[0]) {
        case 0:
            if (mac->mode == 1 && *(u16 *)((u8 *)WL_WORK + 0x332) == 1) {
                status = 13;
                reply = 1;
            } else if (mac->mode == 1) {
                reply = 1;
                if (frame->body[1] == 1) {
                    status = 0;
                } else {
                    status = 14;
                    seq = 2;
                }
            } else if (mac->mode == 1) {
            } else if (frame->body[1] == 2 && cur->req->algorithm == 0 && WlMem_IsSameMac(cur->req->bssid, frame->addr2) && cur->code == 0x31) {
                WlWork_CancelAlarm();
                if (frame->body[2]) {
                    cur->reply[2] = 12;
                    cur->reply[3] = frame->body[2];
                } else {
                    FUN_037c62c0(0x30);
                    cur->reply[2] = 0;
                    cur->reply[3] = 0;
                }
                cur->code = 0x35;
                FUN_037c5628(2, 2);
            }
            break;
        case 1:
            if (mac->mode == 1) {
                WlWork_SetStationState(aid, 0x20);
                if (frame->body[1] == 1) {
                    tx = WlTx_AllocMgmtFrame(frame->addr2, 0x80, 1);
                    if (tx) {
                        tx->algorithm = frame->body[0];
                        tx->seq = seq;
                        tx->status = 0;
                        seed = (u16)(REG_W_RANDOM + (REG_W_RANDOM << 8));
                        if (seed == 0) {
                            seed = 1;
                        }
                        WlRand_SetSeed(seed);
                        WlWork_SetStation0e(aid, seed);
                        p = tx->text;
                        n = WlMem_ReadByte(&tx->length);
                        for (i = 0; i < n; i += 2) {
                            *p++ = WlRand_Next();
                        }
                        WlTx_SendMgmt(tx);
                    }
                } else if (frame->body[1] == 3) {
                    if (WlWork_GetStationState(aid) != 0x20 || WlWork_GetStation0e(aid) == 0) {
                        status = 1;
                        reply = 1;
                    } else {
                        WlRand_SetSeed(WlWork_GetStation0e(frame->aid));
                        ok = CheckChallenge(&frame->body[3]); if (!ok) { reply = 1; status = 15; WlWork_SetStation0e(aid, 0); } else { reply = 1; WlWork_SetStation0e(aid, 0); status = 0; }
                    }
                } else {
                    WlWork_SetStation0e(aid, 0);
                    status = 14;
                    seq = 2;
                    reply = 1;
                }
            } else if (cur->req->algorithm == 1 && WlMem_IsSameMac(cur->req->bssid, frame->addr2)) {
                if (frame->body[1] == 2) {
                    if (cur->code == 0x31) {
                        if (frame->body[2]) {
                            WlWork_CancelAlarm();
                            cur->code = 0x35;
                            cur->reply[2] = 12;
                            cur->reply[3] = frame->body[2];
                            FUN_037c5628(2, 2);
                            FUN_037c62c0(0x20);
                        } else {
                            cur->code = 0x33;
                            tx = WlTx_AllocMgmtFrame(frame->addr2, WlMem_ReadByte((u8 *)&frame->body[3] + 1), 1);
                            if (tx) {
                                tx->frameCtrl |= 0x4000;
                                FUN_037cb78c(frame->body, &tx->algorithm, frame->length + 1);
                                tx->algorithm = frame->body[0];
                                tx->seq = 3;
                                tx->status = 0;
                                WlTx_SendMgmt(tx);
                            }
                        }
                    }
                } else if (frame->body[1] == 4 && cur->code == 0x33) {
                    WlWork_CancelAlarm();
                    if (frame->body[2]) {
                        cur->reply[2] = 12;
                        cur->reply[3] = frame->body[2];
                    } else {
                        FUN_037c62c0(0x30);
                        cur->reply[2] = 0;
                        cur->reply[3] = 0;
                    }
                    cur->code = 0x35;
                    FUN_037c5628(2, 2);
                }
            }
            break;
        default:
            if (mac->mode == 1) {
                status = 13;
                reply = 1;
            }
            break;
        }
    }
send:
    if (reply) {
        tx = WlTx_AllocMgmtFrame(frame->addr2, 0, status ? 1 : 0);
        if (tx) {
            tx->algorithm = frame->body[0];
            tx->seq = seq;
            tx->status = status;
            WlTx_SendMgmt(tx);
        }
    }
}
#pragma pop

void WlRx_HandleDeauth(WlRxFrame *frame)
{
    WlMacState *mac = &WL_WORK->mac;
    u32 aid = frame->aid;

    switch (mac->mode) {
    case 1:
        if (WlWork_GetStationState(aid) > 0x20) {
            WlWork_SetStationState(aid, 0x20);
            WlInd_PostDeauth(frame->addr2, frame->body[0]);
            WlTx_CancelAid(aid);
        }
        break;
    case 2:
    case 3:
        if (mac->state > 0x20 && WlMem_IsSameMac(frame->addr2, mac->unk_82)) {
            FUN_037c62c0(0x20);
            WlWork_DropLink();
            WlInd_PostDeauth(frame->addr2, frame->body[0]);
        }
        break;
    }
}

extern int WlParam_MatchSsid(u16 length, void *ssid);
extern void WlIe_ParseRates(void *ie, u16 *rates);

void WlIe_ParseElements(WlElements *el)
{
    WlMacState *mac = &WL_WORK->mac;
    u8 *p = el->body;
    int left;
    u32 id;
    u32 length;

    el->channel = mac->channel;
    if (el->found & 0x800) {
        el->match |= 1;
    }
    for (left = el->length; left > 0; left -= length + 2) {
        id = WlMem_ReadByte(p++);
        length = WlMem_ReadByte(p++);
        switch (id) {
        case 0:
            if (length <= 0x20) {
                el->found |= 1;
                el->ssid = p - 2;
                if (length == 0 && (el->found & 0x800)) {
                    el->match |= 1;
                } else {
                    el->match &= ~1;
                    if (WlParam_MatchSsid(length, p)) {
                        el->match |= 1;
                    }
                }
            }
            break;
        case 1:
            if (length >= 1) {
                el->found |= 4;
                WlIe_ParseRates(p - 2, &el->basicRates);
                if ((el->basicRates & ~(mac->basicRates | mac->supportedRates)) == 0
                    && mac->basicRates == (mac->basicRates & (el->basicRates | el->allRates))) {
                    el->match |= 4;
                } else {
                    el->match &= ~4;
                }
            }
            break;
        case 2:
            break;
        case 3:
            if (length >= 1) {
                el->found |= 2;
                el->channel = WlMem_ReadByte(p);
                if (el->channel == CUR(WL_WORK)->req->channel) {
                    el->match |= 2;
                } else {
                    el->match &= ~2;
                }
            }
            break;
        case 5:
            if (length >= 3) {
                el->found |= 0x100;
                el->tim = p - 2;
            }
            break;
        case 4:
            if (length >= 6) {
                el->found |= 0x200;
                el->cfParams = p - 2;
            }
            break;
        case 6:
            break;
        case 0xdd:
            if (length < 8 || WlMem_ReadByte(p) != 0 || WlMem_ReadByte(p + 1) != 9 || WlMem_ReadByte(p + 2) != 0xbf || WlMem_ReadByte(p + 3) != 0) {
                el->otherCount++;
                el->otherLength += length + 2;
            } else {
                el->found |= 0x400;
                el->gameInfo = p - 2;
            }
            break;
        default:
            el->otherCount++;
            el->otherLength += length + 2;
            break;
        }
        p += length;
    }
    if (el->found & 8) {
        if ((mac->bssid[0] & 1) || (el->rate & 0x8000)) {
            el->match |= 8;
        }
    }
    if (el->found & 0x30) {
        if ((el->capability & 3) == (mac->beaconFlags & 3)) {
            el->match |= 0x10;
        }
        if ((el->capability & 0x10) == (mac->beaconFlags & 0x10)) {
            el->match |= 0x20;
        }
    }
}

extern void WlHw_SetAid(u16 aid);
extern int WlWork_FindStation(void *mac);
extern u16 WlWork_GetStation14(int idx);
extern void WlWork_SetStation14(int idx, u16 v);
extern void WlWork_SetTxPendingBit(u16 idx, u32 v);
extern void WlWork_SetStationFlag(int idx);
extern u16 *WlTx_BuildReassocRes(int aid, u16 status, void *ssid);
extern void WlTx_BuildPsPoll(u16 aid);
extern void WlTx_StartQueue(int q);

typedef struct WlRxNode { BufNode node; u16 code; u16 words; WlRxFrame frame; } WlRxNode;

static inline void ReassocReq(WlRxFrame *frame)
{
    WlWork *w = WL_WORK;
    u32 length = frame->length;
    u16 aid;
    WlCapability *cap;
    WlElements el;
    u16 status;
    void *f;
    if (length <= 10) {
        return;
    }
    if (w->mac.mode != 1) {
        return;
    }
    if (WlTx_IsMgmtQueued(frame->addr2, 0x30)) {
        return;
    }
    aid = frame->aid;
    if (WlWork_GetStationState(aid) < 0x30) {
        if (!WlTx_IsMgmtQueued(frame->addr2, 0xc0)) {
            f = WlTx_BuildDeauth(frame->addr2, 6, 1);
            if (f) {
                WlTx_SendMgmt(f);
            }
        }
        return;
    }
    if (WlWork_GetStationState(aid) == 0x40) {
        WlWork_SetStationState(aid, 0x30);
        WlInd_PostDisassoc(frame->addr2, 1);
    } else if (WlWork_GetStationAid(aid)) {
        return;
    }
    FUN_037cb7a8(0, &el, sizeof(el));
    el.body = (u8 *)&frame->body[5];
    el.length = length - 10;
    el.found = 0x800;
    WlIe_ParseElements(&el);
    cap = (WlCapability *)&frame->body[0];
    if ((cap->raw & 0xffc2) || (w->cfg.unk_18 == 0 && cap->bits.privacy == 1) || (w->cfg.unk_18 && !cap->bits.privacy)) {
        status = 10;
    } else {
        WlWork_SetStation0c(aid, cap->raw);
        if (!(el.match & 1)) {
            status = 1;
        } else if (!(el.match & 4)) {
            status = 18;
        } else {
            WlWork_SetStationRateSet(aid, el.allRates);
            status = 0;
        }
    }
    f = WlTx_BuildReassocRes(aid, status, el.ssid);
    if (f) {
        WlTx_SendMgmt(f);
    }
}

static inline void PsPoll(WlRxFrame *frame)
{
    WlBufMan *buf = &WL_WORK->buf;
    int aid = frame->aid;
    if (WlWork_GetStationState(aid) != 0x40) {
        return;
    }
    WlWork_SetStationFlag(aid);
    if (buf->txList[1].count) {
        WlTx_StartQueue(1);
    }
    if (buf->txList[0].count) {
        WlTx_StartQueue(0);
    }
}

static inline void AssocRes(WlRxFrame *frame)
{
    WlMacState *mac = &WL_WORK->mac;
    WlCurTask *cur = ((WlCurTask *)((u8 *)(WL_WORK) + 0x404));
    if (mac->mode != 2 && mac->mode != 3) {
        return;
    }
    if (cur->code != 0x51) {
        return;
    }
    if (!WlMem_IsSameMac(cur->req->bssid, frame->addr2)) {
        return;
    }
    WlWork_CancelAlarm();
    if (frame->body[1] == 0) {
        WlHw_SetAid(frame->body[2] & 0xfff);
        WlTx_BuildPsPoll(mac->aid);
        WlMem_CopyMac(mac->unk_82, frame->addr2);
        mac->targetAid = WlWork_FindStation(frame->addr2);
        WlWork_SetStationState(mac->targetAid, 0x40);
    }
    if (frame->body[1] == 0) {
        cur->reply[2] = 0;
        cur->reply[3] = 0;
        FUN_037c62c0(0x40);
    } else {
        cur->reply[2] = 12;
        cur->reply[3] = frame->body[1];
    }
    cur->reply[4] = mac->aid;
    cur->code = 0x53;
    FUN_037c5628(2, 3);
}

static inline void ReassocRes(WlRxFrame *frame)
{
    WlMacState *mac = &WL_WORK->mac;
    WlCurTask *cur = ((WlCurTask *)((u8 *)(WL_WORK) + 0x404));
    if (mac->mode != 2 && mac->mode != 3) {
        return;
    }
    if (cur->code != 0x61) {
        return;
    }
    if (!WlMem_IsSameMac(cur->req->bssid, frame->addr2)) {
        return;
    }
    WlWork_CancelAlarm();
    if (frame->body[1] == 0) {
        WlHw_SetAid(frame->body[2] & 0xfff);
        WlTx_BuildPsPoll(mac->aid);
        WlMem_CopyMac(mac->unk_82, frame->addr2);
        mac->targetAid = WlWork_FindStation(frame->addr2);
        WlWork_SetStationState(mac->targetAid, 0x40);
        FUN_037c62c0(0x40);
    }
    if (frame->body[1] == 0) {
        cur->reply[2] = 0;
        cur->reply[3] = 0;
        FUN_037c62c0(0x40);
    } else {
        cur->reply[2] = 12;
        cur->reply[3] = frame->body[1];
    }
    cur->reply[4] = mac->aid;
    cur->code = 0x63;
    FUN_037c5628(2, 4);
}

#pragma push
#pragma opt_rotateloops off
#pragma always_inline on
void WlRx_ProcessMgmt(void)
{
    WlWork *w;
    WlBufMan *buf;
    u32 mode;
    WlFrameCtrlBits fc;
    WlRxNode *node;
    u32 aid;
    u32 type;
    u32 subtype;
    u16 seq;
    w = WL_WORK;
    buf = &w->buf;
    mode = w->mac.mode;
    node = (WlRxNode *)buf->mgmtList.head;
    if (node == (WlRxNode *)-1) {
        return;
    }
    if (node->frame.addr1[0] & 1) {
        WL_COUNTER(w, 0x568)++;
    } else {
        WL_COUNTER(w, 0x564)++;
    }
    WL_COUNTER(w, 0x560) += (node->frame.rate & 0xf0) / 16 - 1;
    type = node->frame.frameCtrl.bits.type;
    subtype = node->frame.frameCtrl.bits.subtype;
    aid = WlWork_AllocStation(node->frame.addr2);
    node->frame.aid = aid;
    if (aid == 0xff) {
        node->frame.aid = 0;
        switch (mode) {
        case 1:
        if (type == 0) {
            switch (subtype) {
            case 11:
                WlRx_HandleAuth(&node->frame);
                break;
            case 4:
                WlRx_HandleProbeReq(&node->frame);
                break;
            case 0:
                WlRx_HandleAssocReq(&node->frame);
                break;
            }
        }
        break; }
        goto end;
    }
    WlWork_ResetStationTimeout(aid);
    WlWork_SetStation0a((u16)aid, node->frame.rssi & 0xff);
    if (type == 0) {
        seq = node->frame.seq;
        if (seq == WlWork_GetStation14(aid)) {
            WL_COUNTER(w, 0x578)++;
            goto end;
        }
        WlWork_SetStation14(aid, seq);
    }
    switch (mode) {
    case 1:
        WlWork_SetTxPendingBit(aid, node->frame.frameCtrl.bits.powerMgt);
        if (type == 0) {
            switch (subtype) {
            case 8:
                WlRx_HandleBeacon(&node->frame);
                break;
            case 0:
                WlRx_HandleAssocReq(&node->frame);
                break;
            case 2:
                ReassocReq(&node->frame);
                break;
            case 4:
                WlRx_HandleProbeReq(&node->frame);
                break;
            case 5:
                WlRx_HandleProbeRes(&node->frame, 0);
                break;
            case 10:
                WlRx_HandleDisassoc(&node->frame);
                break;
            case 11:
                WlRx_HandleAuth(&node->frame);
                break;
            case 12:
                WlRx_HandleDeauth(&node->frame);
                break;
            }
        } else if (type == 1) {
            switch (subtype) { case 10: PsPoll(&node->frame); break; }
        }
        break;
    case 2:
    case 3:
        if (type == 0) {
            switch (subtype) {
            case 8:
                WlRx_HandleBeacon(&node->frame);
                break;
            case 1:
                AssocRes(&node->frame);
                break;
            case 3:
                ReassocRes(&node->frame);
                break;
            case 5:
                WlRx_HandleProbeRes(&node->frame, 0);
                break;
            case 10:
                WlRx_HandleDisassoc(&node->frame);
                break;
            case 11:
                WlRx_HandleAuth(&node->frame);
                break;
            case 12:
                WlRx_HandleDeauth(&node->frame);
                break;
            }
        }
        break;
    }
end:
    FUN_037c5998(&buf->mgmtList, node);
    if (buf->mgmtList.count) {
        FUN_037c5628(1, 7);
    }
}
#pragma pop

