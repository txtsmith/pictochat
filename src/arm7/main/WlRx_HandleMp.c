// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

extern void WlWork_ResetStationTimeout(int idx);
extern int WlMem_IsSameMac(const void *a, const void *b);

#define R16(a) (*(volatile u16 *)(a))

typedef struct WlFrameCtrlBits { u16 version : 2; u16 type : 2; u16 subtype : 4; u16 toDs : 1; u16 fromDs : 1; u16 moreFrag : 1; u16 retry : 1; u16 powerMgt : 1; u16 moreData : 1; u16 wep : 1; u16 order : 1; } WlFrameCtrlBits;
typedef union WlFrameCtrl { u16 raw; WlFrameCtrlBits bits; } WlFrameCtrl;

typedef struct WlRxFrame {
    u16 code; u16 aid; u16 unk_04; u16 length; u16 rate; u16 unk_0a; u16 unk_0c; u16 unk_0e; u16 macLen; u16 rssi;
    WlFrameCtrl frameCtrl; u16 duration; u16 addr1[3]; u16 addr2[3]; u16 addr3[3]; u16 seq; u16 body[1];
} WlRxFrame;

typedef struct WlRxInd { u8 unk_00[0xc]; u16 code; u16 words; WlRxFrame frame; } WlRxInd;

int WlRx_HandleMp(WlRxFrame *frame)
{
    WlMacState *mac = &WL_WORK->mac;
    WlRxState *rx = &WL_WORK->rx;
    WlRxInd *ind;
    u16 bits;
    int n;

    if (mac->state != 0x40) {
        return 1;
    }
    if (!WlMem_IsSameMac(frame->addr2, mac->bssid) || !WlMem_IsSameMac(frame->addr3, mac->unk_82)) {
        return 1;
    }
    if ((frame->body[1] & (u16)(1 << mac->aid)) == 0) {
        ((u16 *)rx)[3] = 0;
    } else {
        ((u16 *)rx)[3] = 0x2000;
    }
    bits = R16(0x04808098);
    if (bits & 0x8000) {
        if (((WlTxHeader *)((u8 *)0x04804000 + (u16)(bits << 1)))->retryCount) {
            ((u16 *)rx)[3] |= 0x4000;
        }
    }
    WlWork_ResetStationTimeout(mac->targetAid);
    frame->length = frame->macLen - 28;
    ind = (WlRxInd *)((u8 *)frame - 0x10);
    ind->code = 0x182;
    ind->words = (frame->length + 49u) >> 1;
    n = 0;
    for (bits = ind->frame.body[1]; bits; bits >>= 1) {
        if (bits & 1) {
            n++;
        }
    }
    ind->frame.rate |= ((u16 *)rx)[3] | (R16(0x04808098) & 0x8000) >> 4 | (R16(0x04808094) & 0x8000) >> 3;
    ind->frame.unk_0a = ind->frame.unk_0c + ((n * (ind->frame.body[0] + 10) + 0xfcu) >> 4);
    FUN_037c5de8(&WL_WORK->buf.allocList, ind);
    return 0;
}
