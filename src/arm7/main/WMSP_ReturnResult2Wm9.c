// flags: -O4,s -noThumb
#include "include/nitro/os/mutex.h"
#include "include/os_wram_arm7.h"
#include "include/os_thread.h"

extern int FUN_022cccd0(int tag, u32 data, int err);   // PXI_SendWordByFifo through its veneer
extern u8 G_02319604[];

void WMSP_ReturnResult2Wm9(u32 data)
{
    while (FUN_022cccd0(10, data, 0) < 0) {
        FUN_022c49bc(0x100);
    }
    OS_UnlockMutex((OSMutex *)G_02319604);
}
