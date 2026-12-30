// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

extern int WlFirmware_Read(int a, int b, void *c);
extern u16 WlHw_ReadBb(u16 v);
extern u32 WlHw_WriteBb(u32 cmd, u32 data);
extern void WlHw_Wait(u32 usec);
extern void WlWork_StopPeriodicAlarm(void);
extern int WlWork_CheckConfigCrc(u32 *result);
extern u16 WlHw_SetChannel(u16 channel, int fromCache);
typedef struct WlMsg { u8 unk_00[0xe]; u16 length; u16 body[1]; } WlMsg;
typedef struct WlReply { u16 unk_00; u16 length; u16 result; u16 body[1]; } WlReply;

#define R16(a) (*(volatile u16 *)(a))

int WlDev_HandleTestSignal(WlMsg *req, WlReply *reply)
{
    WlMacState *mac = &WL_WORK->mac;
    u32 value;
    u32 i;

    reply->length = 1;
    if ((mac->state & 0xf0) != 0x10) {
        return 1;
    }
    if (req->body[0] > 1) {
        return 5;
    }
    if (req->body[2] != 10 && req->body[2] != 20) {
        return 5;
    }
    if (req->body[1] > 4) {
        return 5;
    }
    if (WlWork_CheckConfigCrc(NULL)) {
        return 14;
    }
    switch (req->body[0]) {
    case 1:
        if (mac->state != 0x10) {
            return 1;
        }
        value = 0;
        WlFirmware_Read(101, 1, &value);
        if (value != WlHw_ReadBb(1)) {
            WlHw_WriteBb(1, value);
            WlHw_Wait(5000);
        }
        switch (req->body[1]) {
        case 0:
        case 1:
        case 2:
            mac->state = 0x11;
            WlHw_SetChannel(req->body[3], 1);
            R16(0x04808040) = 0x8000;
            WlHw_Wait(1500);
            *(u16 *)((u8 *)mac + 0x16) = req->body[2];
            value = WlHw_ReadBb(2);
            if (req->body[1] <= 1) {
                value |= 0x10;
            }
            R16(0x048081a4) = req->body[2];
            if (req->body[1] == 1) {
                value |= 0x20;
                R16(0x048081a2) = 3;
            } else {
                R16(0x048081a2) = req->body[1];
            }
            WlHw_WriteBb(2, value);
            R16(0x048081a0) = 0x823;
            break;
        case 3:
        case 4: {
            WlMacState *m = &WL_WORK->mac;
            u16 *h;
            u16 *p;
            FUN_037c5e70();
            FUN_037c6220();
            *(u16 *)((u8 *)m + 0xac) = WlHw_ReadBb(6);
            if (req->body[1] == 4) {
                WlHw_WriteBb(6, 0);
            }
            h = (u16 *)0x04804000;
            FUN_037cb774(0, h, 12);
            h[4] = 20;
            h[5] = 2000;
            p = &h[6];
            for (i = 0; i < 0x7ec; i += 2) {
                *p++ = 0x5555;
            }
            h[6] = 8;
            R16(0x04808194) = 6;
            m->state = 0x12;
            *(u16 *)((u8 *)m + 0x18) = 1;
            WlHw_SetChannel(req->body[3], 1);
            R16(0x04808040) = 0x8000;
            WlHw_Wait(1500);
            R16(0x04808012) = 2;
            R16(0x04808004) = 1;
            R16(0x048080ae) = 1;
            R16(0x048080a0) = (u16)(((u32)h & 0x3fff) >> 1) | 0x8000;
            break;
        }
        }
        break;
    case 0:
        if (mac->state == 0x11) {
            WlWork_StopPeriodicAlarm();
            R16(0x048081a0) = 0;
            R16(0x048081a2) = 1;
            R16(0x04808040) = 0;
            value = WlHw_ReadBb(2);
            value &= ~0x30;
            WlHw_WriteBb(2, value);
        } else if (mac->state == 0x12) {
            *(u16 *)((u8 *)mac + 0x18) = 0;
            while (R16(0x04808004)) {
            }
            WlHw_WriteBb(6, *(u16 *)((u8 *)mac + 0xac));
        } else {
            return 1;
        }
        mac->state = 0x10;
        break;
    }
    return 0;
}
