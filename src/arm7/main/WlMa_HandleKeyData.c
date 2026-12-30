// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

extern void WlMem_CopyMacTriple(void *dst, const void *a, const void *b, const void *c);
extern void WlHw_RestoreAid(void);
extern void WlWork_UpdateCounters(void);
extern const u16 G_023165e4[], G_023165f4[];
typedef struct WlReply { u16 unk_00; u16 length; u16 result; u16 body[1]; } WlReply;

#define R16(a) (*(volatile u16 *)(a))
#define W_TXBUF_REPLY1 R16(0x04808094)

typedef struct WlKeyReq { u8 unk_00[0x10]; u16 length; u16 wmHeader; const void *data; } WlKeyReq;
typedef struct WlTxReplyView { u8 unk_00[0x50]; WlTxSlot reply[2]; } WlTxReplyView;

int WlMa_HandleKeyData(WlKeyReq *req, WlReply *reply)
{
    WlWork *w = WL_WORK;
    WlMacCfg *cfg = &w->cfg;
    WlTxReplyView *tx = (WlTxReplyView *)&w->tx;
    u16 features = w->features;
    WlTxHeader *frame;
    int i;
    WlTxHeader *h;
    u16 *end;
    u32 irq;

    reply->length = 1;
    if (cfg->mode != 2) {
        return 11;
    }
    if (req->length > 0x204) {
        return 5;
    }
    i = tx->reply[0].active ? 1 : 0;
    if (tx->reply[i].active) {
        return 8;
    }
    if (W_TXBUF_REPLY1 & 0x8000) {
        return 8;
    }
    frame = tx->reply[i].macFrame;
    h = frame;
    h->status = 0;
    h->retryCount = 0;
    *(u16 *)((u8 *)h + 8) = 20;
    h->bodyLen = req->length + 30;
    h->frameCtrl = 0x118;
    WlMem_CopyMacTriple(h->addr1, w->mac.bssid, cfg->unk_08, G_023165e4);
    h->body[0] = req->wmHeader;
    if (req->length) {
        if (i == 0) {
            WlWork_UpdateCounters();
        }
        WlMem_Copy16(&h->body[1], req->data, req->length);
    }
    if (features & 4) {
        end = (u16 *)(((u32)h->body + (2 + req->length) + 3) & ~3);
        end[0] = 0xb6b8;
        end[1] = 0x1d46;
    }
    irq = FUN_037c9084(0x01000000);
    tx->reply[i].active = 2;
    tx->reply[i].pad_02++;
    W_TXBUF_REPLY1 = ((u32)h & 0x3fff) >> 1 | 0x8000;
    if (!cfg->bit7) {
        WlHw_RestoreAid();
    }
    FUN_037c904c(irq);
    return 0;
}
