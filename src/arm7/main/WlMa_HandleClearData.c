// flags: -O4,s -noThumb
#include "include/nds/types.h"

extern void WlTx_ResetHw(void);
extern void WlTx_AbortCmd(void);
typedef struct WlMsg { u8 unk_00[0xe]; u16 length; u16 body[1]; } WlMsg;
typedef struct WlReply { u16 unk_00; u16 length; u16 result; u16 body[1]; } WlReply;
extern void WlTx_AbortData(void);

int WlMa_HandleClearData(WlMsg *req, WlReply *reply)
{
    reply->length = 1;
    if (req->body[0] & 1) {
        WlTx_ResetHw();
    }
    if (req->body[0] & 2) {
        WlTx_AbortCmd();
    }
    if (req->body[0] & 4) {
        WlTx_AbortData();
    }
    return 0;
}
