// flags: -O4,p
#include "include/nds/types.h"
#include "include/rtc_sp_arm7.h"

extern void FUN_022cd194(int);

void RTCi_ReadStatus1(void *data)
{
    FUN_022cd194(0x8000);
    RTCi_Transfer(134, 0, data, 1);
}
