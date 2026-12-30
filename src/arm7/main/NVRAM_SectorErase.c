// flags: -O4,s
#include "include/spi_sp_arm7.h"
#include "include/spi_regs_arm7.h"

#pragma push
#pragma thumb on

#define SPI_WaitBusy() while (REG_SPICNT & 0x80) {}

void NVRAM_SectorErase(u32 address)
{
    u16 a = (address & 0xff0000) >> 16;
    u16 b = (address & 0xff00) >> 8;
    u16 c = address & 0xff;

    SPI_WaitBusy();
    REG_SPICNT = 0x8900;
    REG_SPIDATA = 0xd8;
    SPI_WaitBusy();
    NVRAMi_SendByte(a);
    NVRAMi_SendByte(b);
    REG_SPICNT = 0x8100;
    NVRAMi_SendByte(c);
}
#pragma pop
