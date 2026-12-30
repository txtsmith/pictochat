// flags: -O4,s
#include "include/spi_sp_arm7.h"
#include "include/os_wram_arm7.h"

#pragma push
#pragma thumb on
#pragma dont_inline on

void PMi_ResetSystem(void)
{
    u8 value;

    FUN_022c6f28();
    value = PMi_GetRegister(0x10) | 1;
    PMi_SetRegister(0x10, value);
    for (;;) {
    }
}
#pragma pop
