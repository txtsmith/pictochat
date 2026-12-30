// flags: -O4,s
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

#pragma opt_lifetimes off
#pragma opt_rotateloops off
#pragma opt_propagation off
#pragma opt_dead_assignments off
#pragma thumb off

extern void WlWork_RaiseError(int code);
extern int WlMem_IsSameMac(const void *a, const void *b);
extern void WlMem_CopyMac(void *dst, const void *src);
extern void FUN_022e2b28(void *);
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
typedef union WlSeqCtrl { u16 raw; WlFragSeq bits; } WlSeqCtrl;

void WlRx_ProcessFragments(void)
{
    WlRxNode *b1;
    WlFragBuf *fb;
    WlWork *w2;
    int d1;
    WlRxNode *node;
    WlBufMan *buf;
    int idx;
    int d;
    u32 len;
    WlRxFrame *fr;
    int n2;
    WlRxNode *b2;
    u32 i;
    u32 i1;
    WlFragState *f;
    WlWork *w;
    WlFragKey key;
    u16 fc;
    WlFragState *f1;
    int cnt;
    int n1;
    int off;
    int n;
    w = WL_WORK;
    buf = &w->buf;
    node = (WlRxNode *)buf->fragList.head;
    if (node == (WlRxNode *)-1) {
        return;
    }
    if (w->mac.state != 0x40) {
        goto end;
    }
    if (node->frame.macLen > 0x5fc) {
        goto end;
    }
    fc = node->frame.frameCtrl.raw;
    if (fc & 0x100) {
        WlMem_CopyMac(key.dst, node->frame.addr3);
        if (fc & 0x200) {
            goto end;
        }
        WlMem_CopyMac(key.src, node->frame.addr2);
    } else {
        WlMem_CopyMac(key.dst, node->frame.addr1);
        if (fc & 0x200) {
            WlMem_CopyMac(key.src, node->frame.addr3);
        } else {
            WlMem_CopyMac(key.src, node->frame.addr2);
        }
    }
    key.seq.raw = node->frame.seq;
    if ((fc & 0x400) && ((WlSeqCtrl *)&node->frame.seq)->bits.frag == 0) {
        f1 = ((WlFragState *)((u8 *)(WL_WORK) + 0x4e4));
        idx = -1;
        for (i1 = 0; i1 < 3; i1++) {
            if (f1->buf[i1].life) {
                if (WlMem_IsSameMac(f1->buf[i1].key.dst, key.dst) && WlMem_IsSameMac(f1->buf[i1].key.src, key.src)
                       && key.seq.bits.seq == f1->buf[i1].key.seq.bits.seq) {
                n1 = (node->frame.rate & 0xf0) / 16;
                d1 = n1 - f1->buf[i1].key.seq.bits.frag;
                if (d1 == 0 || (d1 & 0x80000000)) {
                    goto end;
                }
                b1 = f1->buf[i1].node;
                d1 = node->frame.macLen - b1->frame.macLen - 24;
                if (d1 == 0 || (d1 & 0x80000000)) {
                    goto end;
                }
                FUN_037cb78c((u8 *)node->frame.body + b1->frame.macLen, (u8 *)b1->frame.body + b1->frame.macLen, d1);
                b1->frame.macLen += d1;
                f1->buf[i1].key.seq.bits.frag = n1;
                (*(u32 *)((u8 *)(WL_WORK) + (0x560))) += n1;
                goto end;
                }
            } else {
                idx = i1;
            }
        }
        if (idx == -1) {
            goto end;
        }
        b2 = FUN_037c58fc(&WL_WORK->buf.allocList, 0x622);
        if (b2) {
        FUN_037cb78c(&key, &f1->buf[idx].key, 0x10);
        f1->buf[idx].life = 5;
        f1->buf[idx].node = b2;
        FUN_037cb78c(&node->frame.rate, &b2->frame.rate, node->frame.macLen + 12);
        FUN_022e2b28(*(void **)((u8 *)WL_WORK + 0x30c));
        n2 = (b2->frame.rate & 0xf0) / 16;
        f1->buf[idx].key.seq.bits.frag = n2;
        (*(u32 *)((u8 *)(WL_WORK) + (0x560))) += n2;
        b2->frame.macLen = node->frame.macLen - 24;
        f1->buf[idx].fragLen = FUN_037c8a00(b2->frame.macLen, n2);
        } else {
            WlWork_RaiseError(4);
        }
        goto end;
    }
    w2 = WL_WORK;
    f = ((WlFragState *)((u8 *)(w2) + 0x4e4));
    node->frame.macLen -= 24;
    for (i = 0; i < 3; i++) {
        if (f->buf[i].life && WlMem_IsSameMac(f->buf[i].key.dst, key.dst) && WlMem_IsSameMac(f->buf[i].key.src, key.src)
            && key.seq.bits.seq == f->buf[i].key.seq.bits.seq) {
            n = f->buf[i].key.seq.raw - key.seq.raw;
            if (n & 0x80000000) {
                goto end;
            }
            off = n * f->buf[i].fragLen;
            d = node->frame.macLen - off;
            if (d == 0 || (d & 0x80000000)) {
                goto end;
            }
            break;
        }
    }
    if (i == 3) {
        goto end;
    }
    fr = &f->buf[i].node->frame;
    len = fr->macLen + d;
    if (len > 0x5e4u) {
        FUN_037c5998(&w2->buf.allocList, (u8 *)fr - 0x10);
        f->buf[i].life = 0;
        goto end;
    }
    FUN_037cb78c((u8 *)node->frame.body + off, (u8 *)fr->body + fr->macLen, d + 1);
    fr->macLen = len;
    cnt = (node->frame.rate & 0xf0) / 16;
    f->buf[i].key.seq.bits.frag += cnt - n;
    (*(u32 *)((u8 *)(WL_WORK) + (0x560))) += cnt;
    if (node->frame.rate & 0x100) {
        goto end;
    }
    f->buf[i].life = 0;
    fr->rate = (fr->rate & ~0xf0) + 0x10;
    fr->macLen += 24;
    switch (fr->rate & 0xf) {
    case 8:
        FUN_037c5a18(&w2->buf.allocList, &w2->buf.dataList, (int)((u8 *)fr - 0x10));
        FUN_037c5628(2, 6);
        break;
    case 0:
        FUN_037c5a18(&w2->buf.allocList, &w2->buf.mgmtList, (int)((u8 *)fr - 0x10));
        FUN_037c5628(1, 7);
        break;
    default:
        FUN_037c5998(&w2->buf.allocList, (u8 *)fr - 0x10);
        break;
    }
end:
    FUN_037c5998(&buf->fragList, node);
    if (buf->fragList.count) {
        FUN_037c5628(2, 9);
    }
}
