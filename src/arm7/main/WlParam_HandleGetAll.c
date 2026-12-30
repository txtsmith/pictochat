// flags: -O4,p -noThumb
#include "include/os_wram_arm7.h"
#include "include/wl_work_arm7.h"

extern void WlMem_CopyMac(void *, int);

int WlParam_HandleGetAll(int a0, u8 *a1)
{
    int t23;
    *(s16 *)(a1 + 0x2) = 33;
    WlMem_CopyMac(a1 + 6, ((int)WL_WORK) + 0x324);
    *(u16 *)(a1 + 0xc) = *(u16 *)((u8 *)WL_WORK + 0x32a);
    *(u16 *)(a1 + 0xe) = WL_WORK->cfg.enableChannel;
    *(u16 *)(a1 + 0x10) = WL_WORK->mac.channel;
    *(u16 *)(a1 + 0x12) = WL_WORK->cfg.mode;
    *(u16 *)(a1 + 0x14) = *(u16 *)((u8 *)WL_WORK + 0x330);
    *(u16 *)(a1 + 0x16) = WL_WORK->cfg.unk_18;
    *(u16 *)(a1 + 0x18) = WL_WORK->cfg.wepKeyId;
    *(s16 *)(a1 + 0x1a) = WL_WORK->cfg.beaconType;
    *(s16 *)(a1 + 0x1c) = WL_WORK->cfg.resBcSsid;
    *(u16 *)(a1 + 0x1e) = WL_WORK->mac.unk_7e;
    t23 = WL_WORK->cfg.beaconAdjust;
    *(u16 *)(a1 + 0x20) = t23;
    FUN_037cb78c((const void *)(((int)WL_WORK) + 0x384), a1 + 34, 32);
    *(s16 *)(a1 + 0x42) = WL_WORK->cfg.bit2;
    *(u16 *)(a1 + 0x44) = *(u16 *)((u8 *)WL_WORK + 0x332);
    return 0;
}
