// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"

extern int WlParam_SetDtimPeriod(u16 v);
typedef struct WlMsg { u8 unk_00[0xe]; u16 length; u16 body[1]; } WlMsg;
typedef struct WlReply { u16 unk_00; u16 length; u16 result; u16 body[1]; } WlReply;

int WlParam_HandleSetDtimPeriod(WlMsg *req, WlReply *reply)
{
    reply->length = 1;
    if (WL_WORK->cfg.mode != 1) {
        return 11;
    }
    return WlParam_SetDtimPeriod(req->body[0]);
}
