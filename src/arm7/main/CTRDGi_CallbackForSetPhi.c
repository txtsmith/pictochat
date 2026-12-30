// flags: -O4,s
#include "include/nitro/pxi/fifo.h"
#include "include/nitro/os/systemCall.h"
#include "include/os_wram_arm7.h"
#include "include/pxi_fifo.h"
#include "include/ctrdg_sp_arm7.h"

#pragma push
#pragma opt_propagation off
#pragma thumb on

#define REG_EXMEMCNT (*(vu16 *)0x04000204)
#define EXMEMCNT_PHI_MASK 0x60

// CTRDGi_CallbackForSetPhi: the ARM9 asks for the slot 2 PHI clock; the answer goes back on the same tag.
void CTRDGi_CallbackForSetPhi(PXIFifoTag tag, u32 data, BOOL err)
{
    if ((data & 0x3f) == 3) {
        u32 phi = (data & 0x01ffffc0) >> 6;

        REG_EXMEMCNT = (REG_EXMEMCNT & ~EXMEMCNT_PHI_MASK) | (phi << 5);
        while (PXI_SendWordByFifo(PXI_FIFO_TAG_CTRDG_PHI, 18, FALSE) != 0) {
            SVC_WaitByLoop(1);
        }
    } else {
        FUN_022c09ac();
    }
}
#pragma pop
