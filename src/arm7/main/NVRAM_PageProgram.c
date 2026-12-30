// flags: -O4,s
#include "include/spi_sp_arm7.h"
#include "include/spi_regs_arm7.h"

#pragma push
#pragma thumb on

#define SPI_WaitBusy() while (REG_SPICNT & 0x80) {}

void NVRAM_PageProgram(u32 address, u32 size, const u8 *src)
{
    u16 a[3];
    int i;
    int n;

    if (size < 1) {
        return;
    }
    // stay inside the 0x100-byte page
    if ((address + size - 1) >> 8 > address >> 8) {
        size = (u16)(0x100 - (u8)address);
    }
    a[0] = (address & 0xff0000) >> 16;
    a[1] = (address & 0xff00) >> 8;
    a[2] = address & 0xff;
    SPI_WaitBusy();
    REG_SPICNT = 0x8900;
    REG_SPIDATA = 0x2;
    for (i = 0; i < 3; i++) {
        SPI_WaitBusy();
        REG_SPIDATA = (u8)a[i];
    }
    for (n = 0; n < (int)size - 1; n++) {
        SPI_WaitBusy();
        REG_SPIDATA = src[n];
    }
    SPI_WaitBusy();
    REG_SPICNT = 0x8100;
    NVRAMi_SendByte(src[n]);
}
#pragma pop
