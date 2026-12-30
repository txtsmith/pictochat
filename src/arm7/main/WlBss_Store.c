// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

extern int WlMem_IsSameMac(const void *a, const void *b);
extern void WlMem_CopyMac(void *dst, const void *src);
extern u8 WlMem_ReadByte(const void *p);
extern void WlMem_WriteByte(void *p, u8 v);
typedef struct WlFrameCtrlBits { u16 version : 2; u16 type : 2; u16 subtype : 4; u16 toDs : 1; u16 fromDs : 1; u16 moreFrag : 1; u16 retry : 1; u16 powerMgt : 1; u16 moreData : 1; u16 wep : 1; u16 order : 1; } WlFrameCtrlBits;
typedef union WlFrameCtrl { u16 raw; WlFrameCtrlBits bits; } WlFrameCtrl;

typedef struct WlRxFrame {
    u16 code; u16 aid; u16 unk_04; u16 length; u16 rate; u16 unk_0a; u16 unk_0c; u16 unk_0e; u16 macLen; u16 rssi;
    WlFrameCtrl frameCtrl; u16 duration; u16 addr1[3]; u16 addr2[3]; u16 addr3[3]; u16 seq; u16 body[1];
} WlRxFrame;

typedef struct WlBssEntry { u16 rssi; u16 channel; u16 capability; u16 bssid[3]; u16 ssidLength; u8 ssid[0x20]; u16 beaconPeriod; u16 life; } WlBssEntry;

#define BSS(w) ((WlBssEntry *)((u8 *)(w) + 0x23c))

void WlBss_Store(u16 channel, WlRxFrame *frame, u8 *ssid)
{
    WlBssEntry *e = BSS(WL_WORK);
    u32 n = WlMem_ReadByte(ssid + 1);
    u32 i;
    u32 empty;
    u32 oldest;
    u32 life;
    WlBssEntry *t;

    if (n > 0x20) {
        return;
    }
    empty = 4;
    oldest = 4;
    life = 0x400;
    for (i = 0; i < 4; i++, e++) {
        if (e->rssi) {
            if (WlMem_IsSameMac(e->bssid, frame->addr3)) {
                goto found;
            }
            if (e->life < life) {
                life = e->life;
                oldest = i;
            }
        } else {
            empty = i;
        }
    }
    if (empty != 4) {
        i = empty;
    } else if (oldest != 4) {
        i = oldest;
    } else {
        return;
    }
found:
    t = &BSS(WL_WORK)[i];
    FUN_037cb774(0, t, sizeof(*t));
    t->life = 0x400;
    t->rssi = (u8)frame->rssi;
    t->channel = channel;
    WlMem_CopyMac(t->bssid, frame->addr3);
    t->ssidLength = WlMem_ReadByte(ssid + 1);
    for (i = 0; i < t->ssidLength; i++) {
        WlMem_WriteByte(&t->ssid[i], WlMem_ReadByte(ssid + 2 + i));
    }
    t->beaconPeriod = frame->body[4];
    t->capability = frame->body[5];
}
