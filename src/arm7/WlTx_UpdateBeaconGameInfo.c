// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"

extern void WlMem_WriteByte(void *dst, u32 value);

int WlTx_UpdateBeaconGameInfo(void)
{
    WlMacState *mac = &WL_WORK->mac;
    WlTxHeader *h = WL_WORK->tx.slot[6].macFrame;
    u8 *tim = (u8 *)h->body + mac->beaconTimOffset;
    u8 *gi;
    u8 *dst;

    if (*(u16 *)((u8 *)mac + 0xa0)) {
        gi = *(u8 **)((u8 *)mac + 0x9c);
        dst = tim + 10;
        if (*(u16 *)((u8 *)mac + 0xa2) & 1) {
            WlMem_Copy16(dst - 1, gi, *(u16 *)((u8 *)mac + 0xa0) + 2);
            WlMem_WriteByte(tim + 9, (u8)(*(u16 *)0x0380fff0 >> 8));
        } else {
            WlMem_Copy16(dst, gi, *(u16 *)((u8 *)mac + 0xa0) + 1);
        }
    }
    WL_WORK->tx.slot[6].macFrame->bodyLen = mac->beaconTimOffset + 0x26 + *(u16 *)((u8 *)mac + 0xa0);
    WlMem_WriteByte(tim + 1, (u8)(*(u16 *)((u8 *)mac + 0xa0) + 8));
    if (WL_WORK->features & 4) {
        u16 *end = (u16 *)((u32)(tim + 13 + *(u16 *)((u8 *)mac + 0xa0)) & ~3);
        end[0] = 0xb6b8;
        end[1] = 0x1d46;
    }
    *(u16 *)((u8 *)mac + 0xa4) = 0;
    return 0;
}
