// flags: -O4,s
#include "include/spi_sp_arm7.h"
#include "include/spi_regs_arm7.h"

#pragma push
#pragma thumb on

#define SPI_WaitBusy() while (REG_SPICNT & 0x80) {}

void NVRAM_ReadDataBytes(u32 address, u32 size, u8 *dst)
{
    u16 a[3];
    int i;
    u32 n;

    if (size < 1) {
        return;
    }
    a[0] = (address & 0xff0000) >> 16;
    a[1] = (address & 0xff00) >> 8;
    a[2] = address & 0xff;
    SPI_WaitBusy();
    REG_SPICNT = 0x8900;
    REG_SPIDATA = 0x3;
    for (i = 0; i < 3; i++) {
        SPI_WaitBusy();
        REG_SPIDATA = (u8)a[i];
    }
    SPI_WaitBusy();
    for (n = 0; n < size - 1; n++) {
        REG_SPIDATA = 0;
        SPI_WaitBusy();
        dst[n] = REG_SPIDATA;
    }
    REG_SPICNT = 0x8100;
    NVRAMi_ReceiveByte();
    dst[n] = REG_SPIDATA;
}
#pragma pop

void NVRAMi_ReceiveByte(void)
{
    REG_SPIDATA = 0;
    while (((REG_SPICNT) & 128) != 0) {
    }
}

#pragma push
#pragma thumb on

void NVRAM_ReadDataBytesAtHigherSpeed(u32 address, u32 size, u8 *dst)
{
    u16 a[3];
    int i;
    u32 n;

    if (size < 1) {
        return;
    }
    a[0] = (address & 0xff0000) >> 16;
    a[1] = (address & 0xff00) >> 8;
    a[2] = address & 0xff;
    SPI_WaitBusy();
    REG_SPICNT = 0x8900;
    REG_SPIDATA = 0xb;
    for (i = 0; i < 3; i++) {
        SPI_WaitBusy();
        REG_SPIDATA = (u8)a[i];
    }
    SPI_WaitBusy();
    REG_SPIDATA = 0;
    SPI_WaitBusy();
    for (n = 0; n < size - 1; n++) {
        REG_SPIDATA = 0;
        SPI_WaitBusy();
        dst[n] = REG_SPIDATA;
    }
    REG_SPICNT = 0x8100;
    NVRAMi_ReceiveByte();
    dst[n] = REG_SPIDATA;
}
#pragma pop
