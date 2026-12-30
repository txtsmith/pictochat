// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

extern int WlWork_FindStation(void *mac);
extern u16 WlWork_GetStationState(int idx);
extern u16 WlWork_GetStationAid(int idx);
extern void WlWork_SetTxPendingBit(u16 idx, u32 v);
extern void WlWork_ResetStationTimeout(int idx);
extern int WlMem_IsSameMac(const void *a, const void *b);
extern void WlMem_WriteByte(void *p, u8 v);
extern u16 *WlTx_BuildDeauth(void *dest, u16 reason, int check);
extern int WlTx_IsMgmtQueued(void *mac, u16 type);
extern void WlTx_SendMgmt(void *frame);
typedef struct WlFrameCtrlBits { u16 version : 2; u16 type : 2; u16 subtype : 4; u16 toDs : 1; u16 fromDs : 1; u16 moreFrag : 1; u16 retry : 1; u16 powerMgt : 1; u16 moreData : 1; u16 wep : 1; u16 order : 1; } WlFrameCtrlBits;
typedef union WlFrameCtrl { u16 raw; WlFrameCtrlBits bits; } WlFrameCtrl;

typedef struct WlRxFrame {
    u16 code; u16 aid; u16 unk_04; u16 length; u16 rate; u16 unk_0a; u16 unk_0c; u16 unk_0e; u16 macLen; u16 rssi;
    WlFrameCtrl frameCtrl; u16 duration; u16 addr1[3]; u16 addr2[3]; u16 addr3[3]; u16 seq; u16 body[1];
} WlRxFrame;

typedef struct WlMpReply { u16 length; u8 rssi; u8 rate; u16 unk_04[2]; u16 data[1]; } WlMpReply;
typedef struct WlMpEnd { u8 unk_00[0x10]; u16 errorBits; u8 unk_12[4]; u16 stride; u16 unk_18; u8 replies[1]; } WlMpEnd;

void WlRx_HandleMpReply(WlRxFrame *frame)
{
    WlTxState *tx = &WL_WORK->tx;
    u16 *expected;
    WlMpEnd *end = (WlMpEnd *)tx->cmdReq;
    u8 *bytes;
    int aid;
    u16 bit;
    u16 *deauth;
    WlMpReply *r;
    u32 b;

    if (tx->slot[WL_TX_SLOT_CMD].active == 0) {
        return;
    }
    if (!WlMem_IsSameMac(frame->addr1, WL_WORK->mac.bssid)) {
        return;
    }
    if (frame->macLen - 24 > end->stride - 8) {
        return;
    }
    bytes = (u8 *)tx;
    aid = WlWork_FindStation(frame->addr2);
    if (aid == 0xff || (aid && WlWork_GetStationState(aid) != 0x40)) {
        if (WlTx_IsMgmtQueued(frame->addr2, 0xc0)) {
            return;
        }
        deauth = WlTx_BuildDeauth(frame->addr2, 7, 0);
        if (deauth) {
            deauth[0] = 2;
            WlTx_SendMgmt(deauth);
        }
        return;
    }
    if (aid == 0) {
        return;
    }
    WlWork_SetTxPendingBit(aid, frame->frameCtrl.bits.powerMgt);
    WlWork_ResetStationTimeout(aid);
    bit = 1 << WlWork_GetStationAid(aid);
    if (bit & *(u16 *)(bytes + 0x9a)) {
        return;
    }
    if (!(bit & *(u16 *)(bytes + 0x98))) {
        return;
    }
    *(u16 *)(bytes + 0x9a) |= bit;
    end->errorBits &= ~bit;
    expected = (u16 *)(bytes + 0x98);
    r = (WlMpReply *)end->replies;
    for (bit >>= 1; bit != 1; bit >>= 1) {
        if (bit & *expected) {
            r = (WlMpReply *)((u8 *)r + end->stride);
        }
    }
    r->length = frame->macLen - 24;
    WlMem_WriteByte(&r->rate, frame->rssi);
    WlMem_WriteByte(&r->rssi, frame->unk_0e);
    if (r->length) {
        FUN_037cb78c(frame->body, r->data, r->length + 1);
    }
}
