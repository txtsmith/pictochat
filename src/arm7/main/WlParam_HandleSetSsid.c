// flags: -O4,p -noThumb
#include "include/nds/types.h"

extern void FUN_0230a8bc(int, void *);

void WlParam_HandleSetSsid(u8 *a0, u8 *a1)
{
    *(s16 *)(a1 + 0x2) = 1;
    FUN_0230a8bc(*(u16 *)(a0 + 0x10), a0 + 18);
}
