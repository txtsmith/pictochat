// flags: -O4,p -noThumb
#include "include/wl_work_arm7.h"

extern void WlMem_CopyMac(void *dst, const void *src);

int WlParam_HandleGetMacAddress(int a0, u8 *a1)
{
    WlWork *t0;
    *(s16 *)(a1 + 0x2) = 4;
    t0 = WL_WORK;
    WlMem_CopyMac(a1 + 6, ((u8 *)t0) + 0x324);
    return 0;
}
