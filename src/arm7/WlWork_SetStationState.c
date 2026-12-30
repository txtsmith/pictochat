// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

#pragma opt_common_subs off

typedef struct WlStation {
    u16 state;      /* 0x00 */
    u16 aid;        /* 0x02 */
    u8 unk_04[0x18];
} WlStation;

extern void WlWork_FreeStation(int idx);
extern u16 WlWork_GetStationAid(int idx);
extern void WlWork_ClearStationFlag(u32 bit);

void WlWork_SetStationState(int aid, u32 state)
{
    u32 irq = FUN_037c9084(0x01000000);

    if (state < 0x40) {
        WL_WORK->masks.knownMask |= 1 << aid;
        WL_WORK->masks.assocMask |= 1 << aid;
        if (WL_WORK->mac.mode == 1 && WlWork_GetStationAid(aid)) {
            WlWork_FreeStation(aid);
        }
    } else {
        WL_WORK->masks.assocMask &= ~(1 << aid);
        if ((WL_WORK->masks.activeMask >> aid) & 1) {
            WlWork_ClearStationFlag(aid);
        }
    }
    WL_WORK->cfg.stations[aid].state = state;
    FUN_037c904c(irq);
}
