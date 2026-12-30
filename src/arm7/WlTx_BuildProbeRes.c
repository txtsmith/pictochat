// flags: -O4,s
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

#pragma thumb off
#pragma always_inline on

extern u8 WlMem_ReadByte(const void *p);
extern void WlMem_WriteByte(void *p, u8 v);
extern int WlIe_WriteRates(u8 *dst);
extern int WlIe_WriteSsid(u8 *dst);
extern int WlTx_CanAllocMgmt(void);
extern void WlWork_RaiseError(int code);
extern void WlTx_InitFrameHeader(void *frame, const void *dst);
extern u16 G_0380fff0;

static inline int WriteGameInfo(u8 *g)
{
    WlMacState *m = &WL_WORK->mac;
    WlMacCfg *cfg = &WL_WORK->cfg;
    int k = 0;
    u32 i;
    u32 v;
    u8 *src;
    WlMem_WriteByte(g, 0xdd);
    WlMem_WriteByte(g + 1, WL_WORK->mac.gameInfoLength + 8);
    WlMem_WriteByte(g + 2, 0);
    WlMem_WriteByte(g + 3, 9);
    WlMem_WriteByte(g + 4, 0xbf);
    WlMem_WriteByte(g + 5, 0);
    WlMem_WriteByte(g + 6, cfg->beaconAdjust);
    WlMem_WriteByte(g + 7, cfg->beaconAdjust >> 8);
    v = G_0380fff0;
    WlMem_WriteByte(g + 8, v);
    WlMem_WriteByte(g + 9, v >> 8);
    k += 10;
    if (m->gameInfoLength) {
        src = m->gameInfo;
        if (m->gameInfoOdd & 1) {
            src++;
        }
        for (i = 0; i < m->gameInfoLength; i++) {
            WlMem_WriteByte(g + k, WlMem_ReadByte(src));
            k++;
            src++;
        }
    }
    return k;
}

static inline int WriteChannel(u8 *q)
{
    WlMem_WriteByte(q, 3);
    WlMem_WriteByte(q + 1, 1);
    WlMem_WriteByte(q + 2, WL_WORK->mac.channel);
    return 3;
}

// Builds a probe response for dest; the game info element is written like the one in the beacon.
u8 *WlTx_BuildProbeRes(void *dest)
{
    WlMacState *mac = &WL_WORK->mac;
    u8 *p;
    int n;

    if (!WlTx_CanAllocMgmt()) {
        return NULL;
    }
    p = FUN_037c58fc(&WL_WORK->buf.allocList, mac->gameInfoLength + 0x78);
    if (p == NULL) {
        WlWork_RaiseError(2);
        return p;
    }
    *(u16 *)(p + 0xc) = 0xffff;
    WlTx_InitFrameHeader(p + 0x10, dest);
    *(u16 *)(p + 0x44) = mac->beaconPeriod;
    *(u16 *)(p + 0x46) = mac->beaconFlags;
    n = WlIe_WriteSsid(p + 0x48);
    n += WlIe_WriteRates(p + 0x48 + n);
    n += WriteChannel(p + 0x48 + n);
    n += WriteGameInfo(p + 0x48 + n);
    *(u16 *)(p + 0x16) = n + 12;
    *(u16 *)(p + 0x22) = *(u16 *)(p + 0x16) + 28;
    *(u16 *)(p + 0x24) = 0x50;
    return p + 0x10;
}
