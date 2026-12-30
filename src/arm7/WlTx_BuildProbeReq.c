// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

extern void WlWork_RaiseError(int bits);
extern void WlTx_InitFrameHeader(void *p, void *arg);
extern u32 WlIe_WriteSsid(u8 *dst);
extern u32 WlIe_WriteRates(u8 *dst);

u8 *WlTx_BuildProbeReq(void *addr)
{
    u8 *p = FUN_037c58fc(&WL_WORK->buf.allocList, 0x5a);
    u32 n;

    if (p == NULL) {
        WlWork_RaiseError(2);
        return p;
    }
    *(u16 *)(p + 0xc) = 0xffff;
    WlTx_InitFrameHeader(p + 0x10, addr);
    n = WlIe_WriteSsid(p + 0x3c);
    n = n + WlIe_WriteRates(p + 0x3c + n);
    *(u16 *)(p + 0x16) = n;
    *(u16 *)(p + 0x22) = n + 0x1c;
    *(u16 *)(p + 0x24) = 0x40;
    return p + 0x10;
}
