// flags: -noThumb
#include "include/nitro/wm/wm_sp.h"
int WMSP_GetScanRssi8(int a) {
    int v = a >> 2;
    if ((a & 2) == 0) v += 0x19;
    return v & 0xff;
}

