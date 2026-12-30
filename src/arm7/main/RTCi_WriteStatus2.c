// flags: -O4,p
#include "include/nds/types.h"
#include "include/rtc_sp_arm7.h"

extern void FUN_022cd194(int);
extern void FUN_022cd6b0(void);
extern void FUN_022cd6bc(int, int);
extern void FUN_022cd6c8(void *, int);
extern void FUN_022cd6d4(void);

void RTCi_WriteStatus2(void *data)
{
    FUN_022cd194(0x8000);
    FUN_022cd6b0();
    FUN_022cd6bc(6, 64);
    FUN_022cd6c8(data, 1);
    FUN_022cd6d4();
}
