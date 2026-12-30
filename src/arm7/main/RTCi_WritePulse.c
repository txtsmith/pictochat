// flags: -O4,s
#include "include/nds/types.h"
#include "include/rtc_sp_arm7.h"

extern void FUN_022cd194(int);
extern void FUN_022cd6b0(int, int);
extern void FUN_022cd6bc(int, int);
extern void FUN_022cd6c8(void *, int);
extern void FUN_022cd6d4(void);

int RTCi_WritePulse(void *data)
{
    u16 l0[2];
    int v11;
    FUN_022cd194(0x8000);
    RTCi_Transfer(134, 64, l0, 1);
    if ((11 & ((u32)((l0[0]) << 28) >> 28)) == 1) {
        FUN_022cd6b0(11 & ((u32)((l0[0]) << 28) >> 28), (u32)((l0[0]) << 28) >> 28);
        FUN_022cd6bc(6, 16);
        FUN_022cd6c8(data, 1);
        FUN_022cd6d4();
        v11 = 1;
    } else {
        v11 = 0;
    }
    return v11;
}
