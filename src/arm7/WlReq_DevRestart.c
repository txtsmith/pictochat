// flags: -noThumb
#include "include/wl_request_arm7.h"

WlConfirm *WlReq_DevRestart(WlRequest *req)
{
    return FUN_02303c94(req, 0x0304, 1);
}
