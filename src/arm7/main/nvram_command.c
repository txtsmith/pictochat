// flags: -O4,s
#include "include/spi_sp_arm7.h"
#include "include/os_wram_arm7.h"
#include "include/spi_regs_arm7.h"

#pragma push
#pragma thumb on

void NVRAM_ExecuteProcess(SPIEntry *entry)
{
    u32 state = FUN_022c6f28();

    if (!SPIi_CheckException(SPI_TYPE_NVRAM)) {
        FUN_022c6f34(state);
        SPIi_ReturnResult((u16)entry->command, SPI_RESULT_EXCLUSIVE);
        return;
    }
    SPIi_GetException(SPI_TYPE_NVRAM);
    FUN_022c6f34(state);
    switch (entry->command) {
    case 0x20:
        NVRAM_WriteEnable();
        break;
    case 0x21:
        NVRAM_WriteDisable();
        break;
    case 0x22:
        NVRAM_ReadStatusRegister((u8 *)entry->arg[2]);
        break;
    case 0x23:
        if (!NVRAMi_IsReadable()) {
            SPIi_ReturnResult((u16)entry->command, SPI_RESULT_ILLEGAL_STATUS);
            SPIi_ReleaseException(SPI_TYPE_NVRAM);
            return;
        }
        NVRAM_ReadDataBytes(entry->arg[0], entry->arg[1], (u8 *)entry->arg[2]);
        break;
    case 0x24:
        if (!NVRAMi_IsReadable()) {
            SPIi_ReturnResult((u16)entry->command, SPI_RESULT_ILLEGAL_STATUS);
            SPIi_ReleaseException(SPI_TYPE_NVRAM);
            return;
        }
        NVRAM_ReadDataBytesAtHigherSpeed(entry->arg[0], entry->arg[1], (u8 *)entry->arg[2]);
        break;
    case 0x25:
        if (!NVRAMi_IsWritable()) {
            SPIi_ReturnResult((u16)entry->command, SPI_RESULT_ILLEGAL_STATUS);
            SPIi_ReleaseException(SPI_TYPE_NVRAM);
            return;
        }
        NVRAM_PageWrite(entry->arg[0], (u16)entry->arg[1], (u8 *)entry->arg[2]);
        break;
    case 0x26:
        if (!NVRAMi_IsWritable()) {
            SPIi_ReturnResult((u16)entry->command, SPI_RESULT_ILLEGAL_STATUS);
            SPIi_ReleaseException(SPI_TYPE_NVRAM);
            return;
        }
        NVRAM_PageProgram(entry->arg[0], (u16)entry->arg[1], (u8 *)entry->arg[2]);
        break;
    case 0x27:
        if (!NVRAMi_IsWritable()) {
            SPIi_ReturnResult((u16)entry->command, SPI_RESULT_ILLEGAL_STATUS);
            SPIi_ReleaseException(SPI_TYPE_NVRAM);
            return;
        }
        NVRAM_PageErase(entry->arg[0]);
        break;
    case 0x28:
        if (!NVRAMi_IsWritable()) {
            SPIi_ReturnResult((u16)entry->command, SPI_RESULT_ILLEGAL_STATUS);
            SPIi_ReleaseException(SPI_TYPE_NVRAM);
            return;
        }
        NVRAM_SectorErase(entry->arg[0]);
        break;
    case 0x29:
        NVRAM_DeepPowerDown();
        break;
    case 0x2a:
        NVRAM_ReleaseFromDeepPowerDown();
        break;
    case 0x2b:
        if (!NVRAMi_IsWritable()) {
            SPIi_ReturnResult((u16)entry->command, SPI_RESULT_ILLEGAL_STATUS);
            SPIi_ReleaseException(SPI_TYPE_NVRAM);
            return;
        }
        NVRAM_ChipErase();
        break;
    case 0x2c:
        NVRAM_ReadSiliconId((u8 *)entry->arg[2]);
        break;
    case 0x2d:
        NVRAM_SoftwareReset();
        break;
    default:
        SPIi_ReleaseException(SPI_TYPE_NVRAM);
        SPIi_ReturnResult((u16)entry->command, SPI_RESULT_INVALID_COMMAND);
        return;
    }
    SPIi_ReturnResult((u16)entry->command, SPI_RESULT_SUCCESS);
    SPIi_ReleaseException(SPI_TYPE_NVRAM);
}
#pragma pop

int NVRAMi_IsReadable(void)
{
    u16 l0[2];
    NVRAM_ReadStatusRegister((u8 *)((u8 *)&l0));
    return ((l0[0]) & 1) != 0 ? 0 : 1;
}

int NVRAMi_IsWritable(void)
{
    u16 l0[2];
    int v2;
    NVRAM_ReadStatusRegister((u8 *)((u8 *)&l0));
    if (((l0[0]) & 1) != 0) {
        v2 = 0;
    } else {
        v2 = (2 & (l0[0])) == 0 ? 0 : 1;
    }
    return v2;
}

void NVRAM_WriteEnable(void)
{
    while (((REG_SPICNT) & 128) != 0) {
    }
    REG_SPICNT = 0x8100;
    REG_SPIDATA = 6;
    while (((REG_SPICNT) & 128) != 0) {
    }
}

#pragma push
#pragma thumb on

#define SPI_Wait() while (REG_SPICNT & 0x80) {}

void NVRAMi_SendByte(u32 data)
{
    REG_SPIDATA = (u8)data;
    SPI_Wait();
}
#pragma pop

void NVRAM_WriteDisable(void)
{
    while (((REG_SPICNT) & 128) != 0) {
    }
    REG_SPICNT = 0x8100;
    REG_SPIDATA = 4;
    while (((REG_SPICNT) & 128) != 0) {
    }
}

void NVRAM_ReadStatusRegister(u8 *a0)
{
    while (((REG_SPICNT) & 128) != 0) {
    }
    REG_SPICNT = 0x8900;
    REG_SPIDATA = 5;
    while (((REG_SPICNT) & 128) != 0) {
    }
    REG_SPICNT = 0x8100;
    REG_SPIDATA = 0;
    while (((REG_SPICNT) & 128) != 0) {
    }
    *(u8 *)a0 = REG_SPIDATA;
}
