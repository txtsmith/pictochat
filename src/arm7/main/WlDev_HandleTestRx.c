// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

extern u16 WlHw_SetChannel(u16 channel, int fromCache);
extern int WlHw_SetPowerForce(int a);
typedef struct WlMsg { u8 unk_00[0xe]; u16 length; u16 body[1]; } WlMsg;
typedef struct WlReply { u16 unk_00; u16 length; u16 result; u16 body[1]; } WlReply;

int WlDev_HandleTestRx(WlMsg *req, WlReply *reply)
{
    WlMacState *mac = &WL_WORK->mac;

    reply->length = 1;
    if ((mac->state & 0xf0) != 0x10) {
        return 1;
    }
    switch (req->body[0]) {
    case 1:
        if (mac->state != 0x10) {
            return 1;
        }
        WlHw_SetChannel(req->body[1], 1);
        mac->mode = 0;
        FUN_037c5e70();
        WlHw_SetPowerForce(0x8000);
        mac->state = 0x11;
        break;
    case 0:
        if (mac->state == 0x11) {
            WlHw_SetPowerForce(0);
            FUN_037c6220();
        } else {
            return 1;
        }
        mac->state = 0x10;
        break;
    }
    return 0;
}
