// flags: -O4,p
#include "include/spi_regs_arm7.h"
#include "include/spi_sp_arm7.h"

void NVRAM_ReadSiliconId(u8 *a0)
{
    while (((REG_SPICNT) & 128) != 0) {
    }
    REG_SPICNT = 0x8900;
    REG_SPIDATA = 159;
    while (((REG_SPICNT) & 128) != 0) {
    }
    REG_SPIDATA = 0;
    while (((REG_SPICNT) & 128) != 0) {
    }
    *(u8 *)a0 = REG_SPIDATA;
    REG_SPICNT = 0x8100;
    REG_SPIDATA = 0;
    while (((REG_SPICNT) & 128) != 0) {
    }
    *(u8 *)(a0 + 0x1) = REG_SPIDATA;
}
