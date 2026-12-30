// flags: -O4,p -noThumb
#include "include/os_wram_arm7.h"
#include "include/wl_work_arm7.h"

void WlBss_Clear(void)
{
    FUN_037fea24(0, (void *)(((int)WL_WORK) + 0x23c), 200);
}
