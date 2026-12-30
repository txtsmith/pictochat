// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

typedef struct WlFrameCtrlBits { u16 version : 2; u16 type : 2; u16 subtype : 4; u16 toDs : 1; u16 fromDs : 1; u16 moreFrag : 1; u16 retry : 1; u16 powerMgt : 1; u16 moreData : 1; u16 wep : 1; u16 order : 1; } WlFrameCtrlBits;
typedef union WlFrameCtrl { u16 raw; WlFrameCtrlBits bits; } WlFrameCtrl;

typedef struct WlRxFrame {
    u16 code; u16 aid; u16 unk_04; u16 length; u16 rate; u16 unk_0a; u16 unk_0c; u16 unk_0e; u16 macLen; u16 rssi;
    WlFrameCtrl frameCtrl; u16 duration; u16 addr1[3]; u16 addr2[3]; u16 addr3[3]; u16 seq; u16 body[1];
} WlRxFrame;

typedef struct WlRxNode { BufNode node; u16 code; u16 words; WlRxFrame frame; } WlRxNode;
typedef struct WlFragSeq { u16 frag : 4; u16 seq : 12; } WlFragSeq;
typedef struct WlFragKey { u16 dst[3]; u16 src[3]; union { u16 raw; WlFragSeq bits; } seq; } WlFragKey;
typedef struct WlFragBuf { u16 life; u16 fragLen; WlFragKey key; WlRxNode *node; } WlFragBuf;
typedef struct WlFragState { WlFragBuf buf[3]; } WlFragState;

#define FRAG(w) ((WlFragState *)((u8 *)(w) + 0x4e4))

void WlRx_AgeFragments(void)
{
    WlFragState *f = FRAG(WL_WORK);
    u32 i;

    for (i = 0; i < 3; i++) {
        if (f->buf[i].life) {
            f->buf[i].life--;
            if (f->buf[i].life == 0) {
                FUN_037c5998(&WL_WORK->buf.allocList, f->buf[i].node);
            }
        }
    }
}
