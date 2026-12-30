// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"

typedef struct WlBssEntry { u16 rssi; u16 channel; u16 capability; u16 bssid[3]; u16 ssidLength; u8 ssid[0x20]; u16 beaconPeriod; u16 life; } WlBssEntry;

#define BSS(w) ((WlBssEntry *)((u8 *)(w) + 0x23c))

void WlBss_Age(void)
{
    WlBssEntry *e = BSS(WL_WORK);
    u32 i;

    for (i = 0; i < 4; i++) {
        if (e->life) {
            e->life--;
            if (e->life == 0) {
                e->rssi = 0;
            }
        }
    }
}
