// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"

#pragma opt_loop_invariants off
#pragma optimize_for_size reset

#define REG_W_TIM_OFFSET (*(vu16 *)0x04808084)

typedef struct WlBeaconBody {
    u32 timeStamp[2];
    u16 beaconInterval;
    u16 capability;
    u8 elements[1];
} WlBeaconBody;

extern u8 WlMem_ReadByte(const void *p);
extern void WlMem_WriteByte(void *p, u8 v);
extern void WlMem_CopyMacTriple(void *dst, const void *a, const void *b, const void *c);
extern int WlIe_WriteRates(u8 *dst);
extern u16 WlParam_GetRateCost(void);
extern u16 G_0380fff0;
extern const u16 G_023165dc[];      // the broadcast address

// Builds the beacon frame in its TX slot; returns the length of its body.
int WlTx_BuildBeacon(void)
{
    WlWork *w = WL_WORK;
    WlMacCfg *cfg = &w->cfg;
    WlMacState *mac = &w->mac;
    u32 v;
    WlTxHeader *h = w->tx.slot[6].macFrame;
    u8 *p;
    WlBeaconBody *body;
    u8 *src;

    h->status = 0;
    h->clientBits = 0;
    h->retryCount = 0;
    *(u16 *)&h->unk_06[0] = 0;
    *(u16 *)&h->unk_06[2] = WlParam_GetRateCost();
    h->frameCtrl = 0x80;
    h->duration = 0;
    WlMem_CopyMacTriple(h->addr1, G_023165dc, cfg->unk_08, cfg->unk_08);
    h->seqCtrl = 0;
    body = (WlBeaconBody *)h->body;
    p = body->elements;
    body->timeStamp[0] = 0;
    body->timeStamp[1] = 0;
    body->beaconInterval = mac->beaconPeriod;
    body->capability = mac->beaconFlags;
    if (cfg->beaconType == 0) {
        mac->beaconSsidOffset = p - (u8 *)body;
        WlMem_WriteByte(p++, 0);
        WlMem_WriteByte(p++, mac->ssidLength);
        for (v = 0; v < mac->ssidLength; v++) {
            WlMem_WriteByte(p, WlMem_ReadByte(&mac->ssid[v]));
            p++;
        }
        WlMem_WriteByte(p + (-1 - v), v);
    } else {
        mac->beaconSsidOffset = 0;
    }
    p += WlIe_WriteRates(p);
    WlMem_WriteByte(p++, 3);
    WlMem_WriteByte(p++, 1);
    WlMem_WriteByte(p++, mac->channel);
    mac->beaconFixedEnd = p - (u8 *)body;
    REG_W_TIM_OFFSET = mac->beaconFixedEnd + 2;
    WlMem_WriteByte(p++, 5);
    WlMem_WriteByte(p++, 5);
    WlMem_WriteByte(p++, 0);
    WlMem_WriteByte(p++, mac->dtimPeriod);
    WlMem_WriteByte(p++, 0);
    WlMem_WriteByte(p++, 0);
    WlMem_WriteByte(p++, 0);
    mac->beaconTimOffset = p - (u8 *)body;
    mac->gameInfoOdd = mac->beaconTimOffset & 1;
    WlMem_WriteByte(p++, 0xdd);
    WlMem_WriteByte(p++, mac->gameInfoLength + 8);
    WlMem_WriteByte(p++, 0);
    WlMem_WriteByte(p++, 9);
    WlMem_WriteByte(p++, 0xbf);
    WlMem_WriteByte(p++, 0);
    if (mac->powerMgtMode == 1) {
        WlMem_WriteByte(p++, cfg->beaconAdjust);
        WlMem_WriteByte(p++, cfg->beaconAdjust >> 8);
    } else {
        WlMem_WriteByte(p++, 0xff);
        WlMem_WriteByte(p++, 0xff);
    }
    v = G_0380fff0;
    WlMem_WriteByte(p++, v);
    WlMem_WriteByte(p++, v >> 8);
    src = mac->gameInfo;
    for (v = 0; v < mac->gameInfoLength; v++) {
        WlMem_WriteByte(p, WlMem_ReadByte(src));
        p++;
        src++;
    }
    if (mac->gameInfoOdd) {
        src = mac->gameInfo + mac->gameInfoLength - 1;
        v = 0;
        if (v < mac->gameInfoLength) {
            for (; v < mac->gameInfoLength; v++, src--) {
                WlMem_WriteByte(src + 1, WlMem_ReadByte(src));
            }
        }
    }
    if (WL_WORK->features & 4) {
        src = (u8 *)(((u32)p + 3) & ~3);
        ((u16 *)src)[0] = 0xb6b8;
        ((u16 *)src)[1] = 0x1d46;
    }
    mac->unk_a4 = 0;
    p += 0x1c;
    h->bodyLen = p - (u8 *)body;
    return p - (u8 *)body;
}
