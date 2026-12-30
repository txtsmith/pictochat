// flags: -O4,p
#include "include/spi_regs_arm7.h"
#include "include/spi_sp_arm7.h"

void NVRAM_DeepPowerDown(void)
{
    while (((REG_SPICNT) & 128) != 0) {
    }
    REG_SPICNT = 0x8100;
    REG_SPIDATA = 185;
    while (((REG_SPICNT) & 128) != 0) {
    }
}
