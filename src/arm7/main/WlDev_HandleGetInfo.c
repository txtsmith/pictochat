// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"

extern void WlWork_UpdateCounters(void);
extern void FUN_037cb7bc(const void *src, void *dst, u32 size);
typedef struct WlMsg { u8 unk_00[0xe]; u16 length; u16 body[1]; } WlMsg;
typedef struct WlReply { u16 unk_00; u16 length; u16 result; u16 body[1]; } WlReply;

int WlDev_HandleGetInfo(WlMsg *req, WlReply *reply)
{
    if (WL_WORK->mac.state == 0) {
        return 1;
    }
    reply->length = 0x5c;
    WlWork_UpdateCounters();
    FUN_037cb7bc(&WL_WORK->txOkCount, &reply->body[1], 0xb4);
    return 0;
}
