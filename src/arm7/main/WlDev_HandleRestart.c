// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"
#include "include/os_wram_arm7.h"

extern void WlWork_Reset(void);
typedef struct WlMsg { u8 unk_00[0xe]; u16 length; u16 body[1]; } WlMsg;
typedef struct WlReply { u16 unk_00; u16 length; u16 result; u16 body[1]; } WlReply;

int WlDev_HandleRestart(WlMsg *req, WlReply *reply)
{
    reply->length = 1;
    if (WL_WORK->mac.state >= 0x20) {
        FUN_037c6220();
    }
    WlWork_Reset();
    return 0;
}
