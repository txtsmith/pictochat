// flags: -O4,p -noThumb
#include "include/wm_sp_arm7.h"
#include "include/nitro/wm/wm_sp.h"

// Sets mp_childSize without touching the maximums.
void WMSP_SetChildSize(u16 size)
{
    WMStatus *status = wmspW.status;
    status->mp_childSize = size;
    if (status->aid == 0) {
        status->mp_recvSize = size + 2;
    } else {
        status->mp_sendSize = size + 2;
    }
}
