// flags: -O4,s
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

#pragma thumb off

#define WL_COUNTER(w, off) (*(u32 *)((u8 *)(w) + (off)))

extern void WlHw_SetPowerState(int a);
extern int WlWork_FindStation(void *mac);
extern u16 WlWork_GetStationState(int idx);
extern u16 WlWork_GetStation14(int idx);
extern void WlWork_SetStation14(int idx, u16 v);
extern void WlWork_SetStation0a(u16 idx, u16 v);
extern void WlWork_SetTxPendingBit(u16 idx, u32 v);
extern void WlWork_ResetStationTimeout(int idx);
extern void WlMem_CopyMac(void *dst, const void *src);
extern u16 *WlTx_BuildDeauth(void *dest, u16 reason, int check);
extern u16 *WlTx_BuildDisassoc(void *dest, u16 reason);
extern int WlTx_IsMgmtQueued(void *mac, u16 type);
extern void WlTx_SendMgmt(void *frame);
typedef struct WlFrameCtrlBits { u16 version : 2; u16 type : 2; u16 subtype : 4; u16 toDs : 1; u16 fromDs : 1; u16 moreFrag : 1; u16 retry : 1; u16 powerMgt : 1; u16 moreData : 1; u16 wep : 1; u16 order : 1; } WlFrameCtrlBits;
typedef union WlFrameCtrl { u16 raw; WlFrameCtrlBits bits; } WlFrameCtrl;

typedef struct WlRxFrame {
    u16 code; u16 aid; u16 unk_04; u16 length; u16 rate; u16 unk_0a; u16 unk_0c; u16 unk_0e; u16 macLen; u16 rssi;
    WlFrameCtrl frameCtrl; u16 duration; u16 addr1[3]; u16 addr2[3]; u16 addr3[3]; u16 seq; u16 body[1];
} WlRxFrame;

typedef struct WlRxNode { BufNode node; u16 code; u16 words; WlRxFrame frame; } WlRxNode;

void WlRx_ProcessData(void)
{
    WlWork *w;
    int dest;
    WlRxNode *node;
    WlMacState *mac;
    WlBufMan *buf;
    long aid;
    void *deauth;
    unsigned long drop;
    const u16 *p;
    w = WL_WORK;
    buf = &w->buf;
    mac = &w->mac;
    node = (WlRxNode *)buf->dataList.head;
    if (node == (WlRxNode *)-1) {
        return;
    }
    if (mac->state != 0x40) {
        FUN_037c5998(&buf->dataList, node);
        return;
    }
    if (node->frame.frameCtrl.bits.toDs) {
        if (node->frame.addr3[0] & 1) {
            WL_COUNTER(w, 0x568)++;
        } else {
            WL_COUNTER(w, 0x564)++;
        }
    } else {
        if (node->frame.addr1[0] & 1) {
            WL_COUNTER(w, 0x568)++;
        } else {
            WL_COUNTER(w, 0x564)++;
        }
    }
    drop = 1;
    WL_COUNTER(w, 0x560) += (node->frame.rate & 0xf0) / 16 - 1;
    switch (mac->mode) {
    case 1:
        if (node->frame.frameCtrl.raw & 1) {
            break;
        }
        aid = WlWork_FindStation(node->frame.addr2);
        if (aid == 0xff || WlWork_GetStationState(aid) != 0x40) {
            if (WlWork_GetStationState(aid) == 0x30) {
                if (WlTx_IsMgmtQueued(node->frame.addr2, 0xa0)) {
                    break;
                }
                deauth = WlTx_BuildDisassoc(node->frame.addr2, 7);
            } else {
                if (WlTx_IsMgmtQueued(node->frame.addr2, 0xc0)) {
                    break;
                }
                deauth = WlTx_BuildDeauth(node->frame.addr2, 7, 1);
            }
            if (deauth) {
                WlTx_SendMgmt(deauth);
            }
            break;
        }
        WlWork_SetTxPendingBit(aid, node->frame.frameCtrl.bits.powerMgt);
        if (node->frame.seq == WlWork_GetStation14(aid)) {
            WL_COUNTER(w, 0x578)++;
            break;
        }
        WlMem_CopyMac(node->frame.addr1, node->frame.addr3);
        drop = 0;
        break;
    case 2:
    case 3:
        if (node->frame.frameCtrl.raw & 1) {
            break;
        }
        if (mac->powerMgtMode && !(node->frame.frameCtrl.raw & 0x2000)) {
            if (node->frame.addr1[0] & 1) {
                mac->unk_8e &= ~1;
            } else if (mac->mode != 3) {
                mac->unk_8e &= ~2;
            }
            if (mac->unk_8e == 0 && buf->txList[0].count == 0 && buf->txList[1].count == 0) {
                WlHw_SetPowerState(1);
            }
        }
        aid = mac->targetAid;
        if (node->frame.seq == WlWork_GetStation14(aid)) {
            WL_COUNTER(w, 0x578)++;
            break;
        }
        WlMem_CopyMac(node->frame.addr2, node->frame.addr3);
        drop = 0;
        break;
    }
    if (!drop) {
        node->frame.aid = aid;
        WlWork_SetStation0a((u16)aid, (u8)node->frame.rssi);
        WlWork_SetStation14(aid, node->frame.seq);
        WlWork_ResetStationTimeout(aid);
        node->frame.length = node->frame.macLen - 24;
        node->code = 0x180;
        node->words = (node->frame.length + 45u) >> 1;
        FUN_037c5de8(&buf->dataList, node);
    } else {
        FUN_037c5998(&buf->dataList, node);
    }
    if (buf->dataList.count) {
        FUN_037c5628(2, 6);
    }
}
