// flags: -O4,s -noThumb
#include "include/nds/types.h"

u16 WMSP_GetAllowedChannel(u16 enable)
{
    u16 allowed = enable & 0x1fff;
    int mid;
    u32 one;
    int i;
    int hi;
    int mask;
    int top;
    int lo;

    if (allowed == 0) {
        return 0;
    }
    for (lo = 0; lo < 16; lo++) {
        if (allowed & (1 << lo)) {
            break;
        }
    }
    for (hi = 15; hi != 0; hi--) {
        if (allowed & (1 << hi)) {
            break;
        }
    }
    top = hi;
    if (top - lo < 5) {
        return 1 << lo;
    }
    mid = (hi + lo) / 2;
    for (i = 0; i < hi - lo; i++) {
        mid += i * ((i % 2) * 2 - 1);
        if (allowed & (1 << mid)) {
            break;
        }
    }
    one = 1;
    if (hi - mid < 5 || mid - lo < 5) {
        mask = one << lo;
        mask = (1 << hi) | mask;
        return mask;
    }
    return (one << mid) | (1 << hi) | (one << lo);
}
