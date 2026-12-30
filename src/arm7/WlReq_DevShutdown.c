// flags: -noThumb
#include "include/wl_request_arm7.h"

WlConfirm *WlReq_DevShutdown(WlRequest *req)
{
    return FUN_02303c94(req, 0x0301, 1);
}
