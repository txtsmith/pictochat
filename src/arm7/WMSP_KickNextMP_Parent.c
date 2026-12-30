// flags: -O4,s -noThumb
#include "include/wm_sp_arm7.h"

// Request handler: a parent sends the next MP frame to the children in the
// request's poll bitmap (WMSP_SendMaMP).
void WMSP_KickNextMP_Parent(void *msg)
{
    if (wmspW.status->state == WM_STATE_MP_PARENT) {
        WMSP_SendMaMP((u16)((u32 *)msg)[1]);
    }
}
