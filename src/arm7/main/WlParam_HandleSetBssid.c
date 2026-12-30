// flags: -O4,p -noThumb
#include "include/nds/types.h"

extern void FUN_0230a858(int, void *);

void WlParam_HandleSetBssid(int a0, u8 *a1)
{
    *(s16 *)(a1 + 0x2) = 1;
    FUN_0230a858(a0 + 16, a1);
}
