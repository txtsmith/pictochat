// flags: -O4,s
#include "include/wl_work_arm7.h"
#include "include/wl_mac_regs.h"
#include "include/os_wram_arm7.h"
#include "include/nitro/os/alarm.h"

#pragma thumb off
#pragma always_inline on

#define REG(a) (*(vu16 *)(a))
#define R_IF REG(0x04808010)
#define R_AID_LOW REG(0x04808028)
#define R_WRCSR REG(0x04808054)
#define R_READCSR REG(0x0480805a)
#define R_REPLY2 REG(0x04808098)
#define R_US0 REG(0x048080f8)
#define R_US1 REG(0x048080fa)
#define MACRAM(i) (*(u16 *)(0x04804000 + (i) * 2))
extern u32 WlRx_WrapAddr(u32 addr);
extern int WlTx_CheckReplyQueues(void);
extern void FUN_00dd3a08(void);
extern void FUN_00dd48a8(int);
extern void WlTask_Add(int cls, int id);
extern void G_0230b3a8(void *arg);
#define WRAP(p) ((u16 *)WlRx_WrapAddr((u32)(p)))
#define UsToTicks(us) ((33514 * (u64)(us)) / 64 / 1000)

// Microsecond counter in units of 16; the second read catches a carry between the halves.
static inline u32 GetTime(void)
{
    u32 t;
    u32 lo = R_US0;
    u32 hi = R_US1;
    u32 lo2 = R_US0;
    u32 hi2 = R_US1;
    if (lo > lo2) {
        t = (lo2 >> 4) | (hi2 << 12);
    } else {
        t = (lo >> 4) | (hi << 12);
    }
    return t;
}
// Walks the frames the MAC has put into the RX ring since the last call: stamps each one,
// skips broken headers, drops repeated or unwanted MP frames (header word 0xffff), and
// moves the read end on. Leaves the frames for the task that empties the ring.
void WlIntr_RxEnd(void)
{
    u32 stamp;
    u32 rate;
    u16 *p4;
    u32 cur;
    WlWork *work;
    int fc;
    u32 end;
    u16 r;
    u32 next;
    u16 *frame;
    u32 code;
    u16 seq;
    u32 check;
    u16 *p1;
    u32 length;
    u16 *p3;
    u32 addr;
    u16 pos;
    u16 *p2;
    WlMacState *mac;
    WlRxState *rx;
    u16 hdr;

    work = WL_WORK;
    mac = &work->mac;
    rx = &work->rx;
    hdr = work->features;
    R_IF = 1;
    if (mac->mode == 0) {
        R_READCSR = R_WRCSR;
    }
    check = hdr & 1;
    while (TRUE) {
        cur = rx->readEnd;
        end = R_WRCSR;
        if (cur == end) {
            break;
        }
        stamp = GetTime();
        if (cur >= 0x8c6 && cur <= 0x8ef) {
            FUN_00dd3a08();
        }
        frame = (u16 *)(cur * 2 + 0x04804000);
        p1 = WRAP(frame + 1);
        p2 = WRAP(p1 + 1);
        p3 = WRAP(p2 + 2);
        p4 = WRAP(frame + 7);
        MACRAM(cur) |= ((u32)*p1 << 1) & 0x400;
        *p2 = stamp;
        length = *p3;
        next = ((length + (cur << 1) + 15) >> 2) << 1;
        if (next >= 4016) {
            next -= (u32)mac->rxBufLen >> 1;
        }
        if (length > 0x92c) {
            *frame = 0xffff;
            next = end;
            *(u16 *)((u8 *)mac + 0xb4) += 1;
        } else if (check && next != end) {
            hdr = MACRAM(next);
            addr = 0x04804000 + next * 2;
            if (addr < 0x04805f5a) {
                rate = *(u16 *)(addr + 6) & 0xff;
            } else {
                addr -= mac->rxBufLen;
                rate = *(u16 *)(addr + 6);
            }
            if ((hdr & 0x7c00) || (rate != 10 && rate != 20) || length > 0xfff) {
                *(u16 *)((u8 *)mac + 0xb4) += 1;
                *frame = 0xffff;
                rx->readEnd = end;
                *p1 = end;
                break;
            }
        }
        code = *frame & 0xf;
        if (code == 12) {
            fc = *WRAP(frame + 6);
            seq = *WRAP(frame + 17);
            if (rx->unk_00 == seq && (fc & 0x800)) {
                *(u32 *)((u8 *)WL_WORK + 0x57c) += 1;
                *frame = 0xffff;
            } else if (WL_WORK->cfg.bit7 == 0 && WL_WORK->mac.state == 0x40) {
                if (R_AID_LOW != 0 && (R_REPLY2 & 0x8000)) {
                    OS_CancelAlarm(&WL_WORK->alarm[2]);
                    OS_SetAlarm(&WL_WORK->alarm[2], UsToTicks(*p4), G_0230b3a8, 0);
                } else {
                    seq = 0xffff;
                    *(u16 *)0x04805f7e = seq;
                    REG(0x0480824c) = seq;
                    REG(0x0480824e) = seq;
                    *frame = seq;
                }
            }
            rx->unk_00 = seq;
            if (WlTx_CheckReplyQueues() & 1) {
                *(u32 *)((u8 *)WL_WORK + 0x5a8) += 1;
            }
        } else if (code == 13) {
            if (WL_WORK->cfg.bit7 == 0 && WL_WORK->mac.state == 0x40) {
                if (R_AID_LOW == 0 || !(R_REPLY2 & 0x8000)) {
                    *frame = 0xffff;
                }
            }
        }
        rx->readEnd = next;
        *p1 = next;
    }
    if (check) {
        pos = R_WRCSR;
        r = WlTx_CheckReplyQueues();
        if (r != 0 && pos == R_WRCSR) {
            if (r & 2) {
                FUN_00dd48a8(0x80);
            } else if (r & 1) {
                FUN_00dd48a8(0x100);
            }
        }
    }
    if (R_READCSR != R_WRCSR) {
        WlTask_Add(0, 15);
    }
}
