// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

extern void WlMem_CopyMac(void *dst, const void *src);
extern void WlWork_RaiseError(int bits);
extern void WlTx_InitFrameHeader(void *p, void *arg);
extern u32 WlIe_WriteSsid(u8 *dst);
extern u32 WlIe_WriteRates(u8 *dst);

u8 *WlTx_BuildReassocReq(void *addr)
{
    WlMacState *mac = &WL_WORK->mac;
    u8 *p = FUN_037c58fc(&WL_WORK->buf.allocList, 100);
    u32 n;

    if (p == NULL) {
        WlWork_RaiseError(2);
        return p;
    }
    *(u16 *)(p + 0xc) = 0xffff;
    WlTx_InitFrameHeader(p + 0x10, addr);
    *(u16 *)(p + 0x3c) = mac->beaconFlags;
    *(u16 *)(p + 0x3e) = mac->listenInterval;
    WlMem_CopyMac(p + 0x40, (u8 *)mac + 0x82);
    n = WlIe_WriteSsid((p + 0x46));
    *(u16 *)(p + 0x16) = n + WlIe_WriteRates((p + 0x46) + n) + 10;
    *(u16 *)(p + 0x22) = *(u16 *)(p + 0x16) + 0x1c;
    *(u16 *)(p + 0x24) = 0x20;
    return p + 0x10;
}
