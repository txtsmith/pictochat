// flags: -O4,p -noThumb
#include "include/nds/types.h"

extern unsigned short WlHw_ReadBb(unsigned short);

int WlParam_HandleGetCcaModeEdTh(int a0, u8 *a1)
{
    *(s16 *)(a1 + 0x2) = 4;
    *(s16 *)(a1 + 0x6) = WlHw_ReadBb(19);
    *(s16 *)(a1 + 0x8) = WlHw_ReadBb(53);
    *(s16 *)(a1 + 0xa) = WlHw_ReadBb(46);
    return 0;
}
