// flags: -O4,s
#include "include/wl_work_arm7.h"
#include "include/wl_mac_regs.h"
#include "include/os_wram_arm7.h"

#pragma push
#pragma thumb off

extern void WlMem_CopyMacTriple(void *dst, const void *a, const void *b, const void *c);
extern void WlWork_UpdateCounters(void);
extern const u16 G_023165f4[];
typedef struct WlReply { u16 unk_00; u16 length; u16 result; u16 body[1]; } WlReply;

// WlReq_MaMp's parameters. flags bit 15 marks a repeat of the last command, and
// its low bits then say which fields the request gives itself.
typedef struct WlMpReq {
    u8 unk_00[0x10];
    u16 flags;
    u16 unk_12;
    u16 txop;
    u16 pollBitmap;
    u16 timeout;
    u16 startCount;
    u16 length;
    u16 wmHeader;
    const void *data;
} WlMpReq;

typedef struct WlMpEntry {
    u16 length;
    u16 rate;
    u16 aid;
    u16 unk_06;
} WlMpEntry;

// The answer sheet the replies are collected in: one entry per polled child.
typedef struct WlMpAck {
    u8 unk_00[12];
    u16 code;
    u16 length;
    u16 pollBitmap;
    u16 errBitmap;
    u16 count;
    u16 size;
    u16 unk_18;
    WlMpEntry entry[1];
} WlMpAck;

// WlTxState as the MP command path sees it.
typedef struct WlTxCmdView {
    WlTxSlot slot[7];
    u32 flags;
    WlMpAck *ack;
    u16 txop;
    u16 timeout;
    u16 pollBitmap;
    u16 unk_9a;
    u16 length;
    u16 unk_9e;
    u16 lastBitmap;
} WlTxCmdView;

// WL request 0x102 (MA-MP): builds the MP command frame in the CMD slot, sets up
// the answer sheet and starts the transmission, at once or timed against the
// microsecond counter. Returns the result code.
int WlMa_HandleMp(WlMpReq *req, WlReply *reply)
{
    WlWork *w;
    int pad;
    u32 enabled;
    u32 start;
    u32 features;
    u32 n;
    WlMpEntry *p;
    int extraTime;
    int extraDur;
    u32 size;
    u32 now;
    WlTxHeader *frame;
    u32 bit;
    WlTxCmdView *tx;
    u32 txreq;
    u16 *end;
    u32 total;
    u32 t;
    u32 count;
    u32 i;
    WlMacCfg *cfg;
    BOOL copy;
    w = WL_WORK;
    cfg = &w->cfg;
    tx = (WlTxCmdView *)&w->tx;
    features = w->features;
    copy = TRUE;
    reply->length = 1;
    if (cfg->mode != 1) {
        return 11;
    }
    if (tx->slot[WL_TX_SLOT_CMD].active) {
        return 8;
    }
    frame = tx->slot[WL_TX_SLOT_CMD].macFrame;
    if (req->flags & 0x8000) {
        if (!(req->flags & 2)) {
            req->txop = tx->txop;
        }
        if (!(req->flags & 4)) {
            req->pollBitmap = tx->lastBitmap;
        }
        if (!(req->flags & 8)) {
            req->timeout = tx->timeout;
        }
        if (!(req->flags & 0x10)) {
            req->length = tx->length;
            copy = FALSE;
        }
    }
    if (req->length > 0x204) {
        return 5;
    }
    bit = 2;
    count = 0;
    for (; bit; bit = (u16)(bit << 1)) {
        if (req->pollBitmap & bit) {
            count++;
        }
    }
    tx->txop = req->txop;
    if (req->txop & 0x8000) {
        req->txop &= 0x7fff;
        n = (u32)(req->txop - 208) >> 2;
        frame->duration = 234;
        if (n > 0x10000) {
            return 5;
        }
    } else {
        if (features & 2) {
            pad = 1;
            extraTime = 2;
            extraDur = 6;
        } else {
            pad = 0;
            extraTime = 0;
            extraDur = 0;
        }
        n = req->txop + pad;
        if (n > pad + 6 + 512) {
            return 5;
        }
        req->txop = n * 4 + 208 + extraTime;
        frame->duration = extraDur + 234;
    }
    size = (n + 9) & ~1;
    total = size * count;
    tx->ack = FUN_037c58fc(&w->buf.allocList, total + 26);
    if (tx->ack == NULL) {
        return 8;
    }
    tx->slot[WL_TX_SLOT_CMD].active = 1;
    tx->slot[WL_TX_SLOT_CMD].pad_02++;
    tx->timeout = req->timeout;
    tx->pollBitmap = req->pollBitmap;
    tx->unk_9a = 0;
    tx->length = req->length;
    tx->unk_9e = req->unk_12;
    frame->status = 0;
    frame->clientBits = req->pollBitmap;
    frame->retryCount = 0;
    *(u16 *)((u8 *)frame + 8) = 20;
    frame->bodyLen = req->length + 34;
    frame->frameCtrl = 0x228;
    frame->duration += (req->txop + 10) * count;
    WlMem_CopyMacTriple(frame->addr1, G_023165f4, w->mac.bssid, cfg->unk_08);
    if ((req->flags & 0x8000) && frame->seqCtrl != 0xffff) {
        txreq = 0x4000;
    } else {
        frame->seqCtrl = 0xffff;
        txreq = 0;
    }
    frame->body[0] = req->txop;
    frame->body[1] = req->pollBitmap;
    frame->body[2] = req->wmHeader;
    if (copy && req->length) {
        WlWork_UpdateCounters();
        WlMem_Copy16(&frame->body[3], req->data, req->length);
    }
    if (features & 4) {
        end = (u16 *)(((u32)&frame->body[2] + (req->length + 2) + 3) & ~3);
        end[0] = 0xb6b8;
        end[1] = 0x1d46;
    }
    tx->ack->code = 0x184;
    tx->ack->length = (total + 11) >> 1;
    tx->ack->pollBitmap = req->pollBitmap;
    tx->ack->count = count;
    tx->ack->size = size;
    tx->ack->unk_18 = 0;
    p = tx->ack->entry;
    for (i = 1, bit = 2; bit; bit = (u16)(bit << 1), i++) {
        if (req->pollBitmap & bit) {
            p->length = 0xffff;
            p->rate = 0;
            p->unk_06 = 0;
            p->aid = i;
            p = (WlMpEntry *)((u8 *)p + size);
        }
    }
    WL_MAC_REG(0x0c4) = req->txop;
    WL_MAC_REG(0x0c0) = frame->duration;
    start = 0x10000u - req->startCount;
    if (req->timeout == 0) {
        t = (req->length + 34) * 4 + 96;
        if (WL_MAC_REG(0x000) != 0x1440) {
            t += 1000;
        }
        t += req->txop * count + 904;
        now = FUN_037c8a00(t + 50, 10);
        enabled = FUN_037cb520();
        WL_MAC_REG(0x118) = now;
        WL_MAC_REG(0x090) = (((u32)frame & 0x3fff) >> 1) | 0x8000 | txreq;
        FUN_037cb534(enabled);
    } else {
        enabled = FUN_037cb520();
        now = FUN_037c8a00((u16)(start + W_US_COUNT0), 10);
        if (now + 3 < req->timeout) {
            WL_MAC_REG(0x118) = req->timeout - now - 1;
            WL_MAC_REG(0x090) = (((u32)frame & 0x3fff) >> 1) | 0x8000 | txreq;
            FUN_037cb534(enabled);
        } else {
            FUN_037cb534(enabled);
            FUN_037c5998(&w->buf.allocList, tx->ack);
            tx->slot[WL_TX_SLOT_CMD].active = 0;
            tx->slot[WL_TX_SLOT_CMD].pad_02--;
            return 5;
        }
    }
    return 0;
}
#pragma pop
