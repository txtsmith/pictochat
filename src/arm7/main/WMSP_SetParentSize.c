// flags: -O4,p -noThumb
#include "include/wm_sp_arm7.h"
#include "include/nitro/wm/wm_sp.h"

// Sets mp_parentSize without touching the maximums.
void WMSP_SetParentSize(u16 size)
{
    WMStatus *status = wmspW.status;
    status->mp_parentSize = size;
    if (status->aid == 0) {
        status->mp_sendSize = size + 4;
    } else {
        status->mp_recvSize = size + 4;
    }
}
