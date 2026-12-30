// flags: -noThumb
#include "include/nitro/wm/wm_sp.h"
#include "include/os_wram_arm7.h"

extern OSVAlarm D_03807230;       // wmspVAlarm

void WMSP_InitVAlarm(void) { FUN_037fe354(&D_03807230); }
