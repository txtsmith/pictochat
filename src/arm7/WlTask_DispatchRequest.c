// flags: -O4,s
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

#pragma opt_common_subs off
#pragma thumb off

extern void WlTask_ReturnRequest(void *list, void *req);
extern void WlTask_Add(int cls, int id);
typedef struct WlReqHandler { u16 minLength; u16 minReply; int (*func)(void *req, void *reply); } WlReqHandler;
extern const WlReqHandler G_02316780[], G_023166f8[], G_023168e8[], G_02316750[], G_02316830[], G_02316720[], G_023167d8[];
typedef struct WlTaskReply { u8 unk_00[0x10]; u16 code; u16 length; u16 result; } WlTaskReply;
typedef struct WlTaskReq { u8 unk_00[0xc]; u16 code; u16 length; u16 args[1]; } WlTaskReq;
typedef struct { WlTaskReq *req; u16 active; } WlCurRequest;

// Runs the request at the head of the list: looks its code up in one of seven handler tables,
// checks the lengths, calls the handler and hands the request back unless it is still busy (0x80).
void WlTask_DispatchRequest(void)
{
    WlTaskReply *reply;
    const WlReqHandler *h;
    u16 index;
    u16 max;
    u16 err = 0;
    WlCurRequest *cur = (WlCurRequest *)((u8 *)WL_WORK + 0x424);
    u16 bit = 0;
    WlTaskReq *req;

    if (cur->active) {
        return;
    }
    req = (WlTaskReq *)WL_WORK->buf.requestList.head;
    cur->req = req;
    if (req == (WlTaskReq *)-1) {
        return;
    }
    reply = (WlTaskReply *)((u16 *)req + req->length);
    if (WL_WORK->cfg.errorFlags) {
        reply->length = 1;
        reply->result = 6;
    } else if (req->code != reply->code) {
        reply->result = 13;
    } else {
        switch (req->code & 0xff00) {
        case 0x000:
            h = G_02316780;
            index = req->code & 0xff;
            bit = 1;
            max = 11;
            if (cur->active & 1) {
                err = 2;
            } else if (WL_WORK->mac.state < 0x20) {
                err = 1;
            }
            break;
        case 0x100:
            h = G_023166f8;
            index = req->code & 0xff;
            bit = 2;
            max = 5;
            if (WL_WORK->mac.state != 0x40) {
                err = 1;
            }
            break;
        case 0x200:
            index = req->code & 0xff;
            if (index < 0x40) {
                if (WL_WORK->mac.state < 0x10) {
                    err = 1;
                }
                h = G_023168e8;
                bit = 4;
                max = 23;
            } else if (index < 0x80) {
                if (WL_WORK->mac.state != 0x40) {
                    err = 1;
                }
                h = G_02316750;
                index -= 0x40;
                bit = 8;
                max = 6;
            } else if (index < 0xc0) {
                if (WL_WORK->mac.state < 0x10) {
                    err = 1;
                }
                h = G_02316830;
                index -= 0x80;
                bit = 0x10;
                max = 23;
            } else {
                if (WL_WORK->mac.state < 0x10) {
                    err = 1;
                }
                h = G_02316720;
                index -= 0xc0;
                bit = 0x20;
                max = 6;
            }
            break;
        case 0x300:
            h = G_023167d8;
            index = req->code & 0xff;
            bit = 0x40;
            max = 11;
            break;
        default:
            index = 1;
            max = 0;
            break;
        }
        if (index > max) {
            err = 3;
        } else if (req->length < h[index].minLength || reply->length < h[index].minReply) {
            err = 4;
        }
        if (err) {
            reply->length = 1;
            reply->result = err;
        } else {
            cur->active |= bit;
            switch (reply->result = h[index].func(req, &reply->code)) { case 0x80: return; case 0x81: cur->active &= ~bit; goto next; }
        }
    }
done:
    cur->active &= ~bit;
    WlTask_ReturnRequest(&WL_WORK->buf.requestList, cur->req);
next:
    if (WL_WORK->buf.requestList.count) {
        WlTask_Add(2, 11);
    }
end:;
}
