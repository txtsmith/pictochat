// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"

extern u32 WlMem_ReadByte(const void *addr);

BOOL WlParam_MatchSsid(u32 length, u8 *ssid)
{
    WlMacState *mac = &WL_WORK->mac;
    u8 *mask;
    u8 *work;
    u8 *own;
    u32 i;
    u32 n;
    u32 m;
    u32 c;
    BOOL prefixOnly;

    if (length > 0x20) {
        return FALSE;
    }
    i = mac->ssidLength;
    n = i;
    if (n == 0) {
        return TRUE;
    }
    work = (u8 *)WL_WORK;
    prefixOnly = *(u16 *)(work + 0x404) == 0x13;
    mask = mac->ssid;
    if (prefixOnly) {
        if (length < n) {
            return FALSE;
        }
        length = n;
    } else if (length != n) {
        return FALSE;
    }
    own = mask;
    mask = own + 0x20;
    for (i = 0; i < length; i++) {
        m = WlMem_ReadByte(mask++);
        c = WlMem_ReadByte(ssid++);
        n = WlMem_ReadByte(own++);
        own++; // no net effect; the two steps decide which register own gets
        own--;
        if ((c | m) != (n | m)) {
            return FALSE;
        }
    }
    return TRUE;
}
