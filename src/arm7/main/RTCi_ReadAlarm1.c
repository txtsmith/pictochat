// flags: -O4,s
#include "include/nds/types.h"
#include "include/rtc_sp_arm7.h"

extern void FUN_022cd194(int);

int RTCi_ReadAlarm1(void *data)
{
    u16 l0[2];
    int v5;
    FUN_022cd194(0x8000);
    RTCi_Transfer(134, 64, l0, 1);
    if (((u32)((l0[0]) << 28) >> 28) == 4) {
        RTCi_Transfer(134, 16, data, 3);
        v5 = 1;
    } else {
        v5 = 0;
    }
    return v5;
}
