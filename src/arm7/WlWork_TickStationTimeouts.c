// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

// Counts down the timeout of every live station entry (0xffff never expires).
// An associated station that runs out goes back to state 0x20 and its queued
// frames are cancelled. A parent marks it lost; then, as for a child whose own
// parent timed out, a slot from WlTx_BuildDeauth for the MAC gets flagged if there
// is one, otherwise a deauth goes out (the child also drops the link). The scan
// stops once every active entry has been seen.

typedef struct WlStation {
    unsigned short state;           /* +0x00 */
    unsigned char pad0[2];
    unsigned short mac[3];          /* +0x04 */
    unsigned char pad1[0xe];
    unsigned short timeout;         /* +0x18 */
    unsigned short unk_1a;
} WlStation;

extern unsigned int WlWork_GetStationState(unsigned int aid);
extern void WlWork_SetStationState(unsigned short aid, unsigned int state);
extern void WlTx_CancelAid(unsigned int aid);
extern void WlWork_SetTxPendingBit(unsigned short aid, int value);
extern unsigned short *WlTx_BuildDeauth(unsigned short *mac, int a, int b);
extern void WlTx_SendMgmt(void);
extern void WlInd_PostDeauth(unsigned short *mac, int reason);
extern void WlWork_DropLink(void);

void WlWork_TickStationTimeouts(void)
{
    WlWork *work = WL_WORK;
    WlStation *st = &work->cfg.stations[1];
    unsigned int aid;
    unsigned int seen = 0;
    unsigned int active = work->masks.activeCount;

    for (aid = 1; aid < work->cfg.stationCount; aid++, st++) {
        if (st->state != 0) {
            if (st->timeout != 0 && st->timeout != 0xffff) {
                st->timeout--;
                if (st->timeout == 0) {
                    if (st->state >= 0x20) {
                        unsigned int prev = WlWork_GetStationState(aid);

                        WlWork_SetStationState(aid, 0x20);
                        WlTx_CancelAid(aid);
                        if (work->mac.mode == 1) {
                            if (prev > 0x20) {
                                unsigned short *ind;

                                WL_WORK->masks.lostMask |= 1 << aid;
                                WlWork_SetTxPendingBit(aid, 0);
                                WL_WORK->masks.knownMask |= 1 << aid;
                                ind = WlTx_BuildDeauth(st->mac, 1, 0);
                                if (ind != 0) {
                                    *ind = 1;
                                    WlTx_SendMgmt();
                                    seen++;
                                    continue;
                                }
                                WlInd_PostDeauth(st->mac, 1);
                            }
                        } else if (aid == work->mac.targetAid) {
                            unsigned short *ind = WlTx_BuildDeauth(st->mac, 1, 0);

                            if (ind != 0) {
                                *ind = 1;
                                WlTx_SendMgmt();
                                seen++;
                                continue;
                            }
                            FUN_037c62c0(0x20);
                            WlWork_DropLink();
                            WlInd_PostDeauth(st->mac, 1);
                        }
                    }
                    st->state = 0;
                    work->masks.activeCount--;
                }
            }
            seen++;
        }
        if (seen >= active) {
            break;
        }
    }
}
