// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"

int WlParam_HandleGetBeaconSendRecvInd(int a0, u8 *a1)
{
    int v3;
    *(s16 *)(a1 + 0x2) = 2;
    if ((u32)(WL_WORK->mac.state) < (u32)16) {
        v3 = 1;
    } else {
        *(s16 *)(a1 + 0x6) = WL_WORK->cfg.beaconSendRecvInd;
        v3 = 0;
    }
    return v3;
}
