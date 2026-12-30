// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

#pragma optimize_for_size reset

extern u32 WlMem_ReadByte(const void *addr);
extern void WlMem_WriteByte(void *dst, u32 value);
extern void WlWork_RaiseError(int bits);
extern void WlTx_InitFrameHeader(void *p, void *arg);
extern u32 WlIe_WriteRates(u8 *dst);
extern u32 WlWork_AllocAid(int idx);
extern u8 *WlWork_GetStationMac(int idx);

u8 *WlTx_BuildAssocRes(int idx, int status, u8 *extra)
{
    u8 *p = FUN_037c58fc(&WL_WORK->buf.allocList, 0x60);
    u32 aid;
    u32 i;
    u8 *dst;
    u32 n;

    if (p == NULL) {
        WlWork_RaiseError(2);
        return p;
    }
    *(u16 *)(p + 0xc) = 0xffff;
    if (status == 0) {
        aid = WlWork_AllocAid(idx);
        if (aid == 0) {
            status = 19;
        }
    } else {
        aid = 0;
    }
    WlTx_InitFrameHeader(p + 0x10, WlWork_GetStationMac(idx));
    *(u16 *)(p + 0x3c) = WL_WORK->mac.beaconFlags;
    *(u16 *)(p + 0x3e) = status;
    *(u16 *)(p + 0x40) = aid;
    if (aid) {
        *(u16 *)(p + 0x40) |= 0xc000;
    }
    *(u16 *)(p + 0x16) = WlIe_WriteRates(p + 0x42) + 6;
    *(u16 *)(p + 0x22) = *(u16 *)(p + 0x16) + 0x1c;
    *(u16 *)(p + 0x24) = 0x10;
    dst = p + 0x24 + *(u16 *)(p + 0x22);
    if (extra) {
        n = WlMem_ReadByte(extra + 1);
        WlMem_WriteByte(dst++, WlMem_ReadByte(extra));
        WlMem_WriteByte(dst++, (u8)n);
        i = 0;
        if (i < n) {
            while (i < n) {
                WlMem_WriteByte(dst, WlMem_ReadByte(extra + 2 + i));
                i++;
                dst++;
            }
        }
    } else {
        WlMem_WriteByte(dst, 0);
        WlMem_WriteByte(dst + 1, 0);
    }
    return p + 0x10;
}
