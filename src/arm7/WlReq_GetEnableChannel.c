// flags: -noThumb
#include "include/wl_request_arm7.h"

WlConfirm *WlReq_GetEnableChannel(WlRequest *req)
{
    return FUN_02303c94(req, 0x0283, 3);
}
