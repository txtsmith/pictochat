// flags: -O4,s
#include "include/spi_regs_arm7.h"
#include "include/spi_sp_arm7.h"

#pragma push
#pragma thumb on

#define SPI_Wait() while (REG_SPICNT & 0x80) {}
#define SPICNT_PM_BYTE 0x8002
#define SPICNT_PM_HOLD 0x8802
#define SPICNT_CODEC_SELECT 0x8202

void PMi_SetRegister(u32 reg, u32 data)
{
    SPI_Wait();
    REG_SPICNT = SPICNT_CODEC_SELECT;
    REG_SPICNT = SPICNT_PM_HOLD;
    PMi_SendByte((u8)reg);
    REG_SPICNT = SPICNT_PM_BYTE;
    REG_SPIDATA = (u8)data;
}
#pragma pop
