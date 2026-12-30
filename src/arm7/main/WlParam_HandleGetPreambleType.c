// flags: -O4,p -noThumb
#include "include/nds/types.h"

int WlParam_HandleGetPreambleType(int a0, u8 *a1)
{
    *(s16 *)(a1 + 0x2) = 2;
    *(s16 *)(a1 + 0x6) = (u32)((*(u16 *)((*(int *)0x0380fff4) + 0x33a)) << 29) >> 31;
    return 0;
}
