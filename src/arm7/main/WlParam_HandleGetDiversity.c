// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"

typedef struct WlMsg { u8 unk_00[0xe]; u16 length; u16 body[1]; } WlMsg;
typedef struct WlReply { u16 unk_00; u16 length; u16 result; u16 body[1]; } WlReply;

int WlParam_HandleGetDiversity(WlMsg *req, WlReply *reply)
{
    reply->length = 3;
    if (WL_WORK->mac.state < 0x10) {
        return 1;
    }
    reply->body[0] = WL_WORK->cfg.diversity;
    reply->body[1] = WL_WORK->cfg.diversityAntenna ^ WL_WORK->cfg.mainAntenna;
    return 0;
}
