// flags: -O4,p
#include "include/comm_queue.h"
#include "include/nitro/mi/memory.h"
#include "include/nitro/os/cache.h"
#include "include/comm_state.h"

#pragma push
#pragma thumb on
#pragma optimize_for_size on

void CommQueue_Init(void)
{
    int i;
    int slot;
    u8 *data;
    CommSlot *slots = G_023a5500;

    for (i = 0; i < COMM_SLOT_COUNT; i++) {
        MIi_CpuClearFast(0, slots[i].data, COMM_SLOT_DATA_SIZE);
        slot = i;
        G_023a5500[slot].length = 0;
        data = slots[i].data;
        DC_StoreRange(data, COMM_SLOT_DATA_SIZE);
    }
    G_023bd5c0.readIndex = 0;
    G_023bd5c0.writeIndex = 0;
    G_023bd5c0.readable = 0;
    G_023bd5c0.written = 0;
}
#pragma pop
