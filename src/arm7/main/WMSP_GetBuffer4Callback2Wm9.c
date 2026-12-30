// flags: -O4,s -noThumb
#include "include/nitro/os/mutex.h"
#include "include/os_wram_arm7.h"

extern u8 G_023190dc[];
extern u8 G_02319604[];

int WMSP_GetBuffer4Callback2Wm9(void)
{
    OS_LockMutex((OSMutex *)G_02319604);
    while ((((*(u16 *)0x02ffff96)) & 1) != 0) {
        FUN_022c49bc(0x100);
    }
    (*(s16 *)0x02ffff96) = ((*(u16 *)0x02ffff96)) | 1;
    return *(int *)(*(int *)(G_023190dc + 0x54c) + 0x8);
}
