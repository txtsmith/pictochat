// flags: -O4,s
#include "include/spi_sp_arm7.h"

#pragma push
#pragma thumb on

void NVRAM_Init(void)
{
    int i;

    for (i = 0; i < SPI_PXI_WORD_NUM; i++) {
        nvramCommand[i] = 0;
    }
}
#pragma pop

#pragma push
#pragma thumb on

extern u16 nvramWords_03806ee4[16];

#define nvramWords nvramWords_03806ee4

void NVRAM_AnalyzeCommand(u32 data)
{
    int i;
    u32 a;
    u32 c;
    u16 command;
    u32 b;

    if (data & SPI_PXI_START) {
        for (i = 0; i < SPI_PXI_WORD_NUM; i++) {
            nvramCommand[i] = 0;
        }
    }
    nvramCommand[SPI_PXI_INDEX(data)] = data;
    if (!(data & SPI_PXI_END)) {
        return;
    }
    command = SPI_PXI_COMMAND(nvramWords[0]);
    switch (command) {
    case 0x22:
    case 0x2c:
        c = (nvramWords[0] << 24) | (nvramWords[1] << 8) | ((u32)(nvramWords[2] & 0xff00) >> 8);
        if (c < 0x02000000 || c >= 0x03000000) {
            SPIi_ReturnResult(command, SPI_RESULT_INVALID_PARAMETER);
            return;
        }
        break;
    case 0x23:
    case 0x24:
        c = (nvramWords[4] << 16) | nvramWords[5];
        if (c < 0x02000000 || c >= 0x03000000) {
            SPIi_ReturnResult(command, SPI_RESULT_INVALID_PARAMETER);
            return;
        }
        a = ((nvramWords[0] & 0xff) << 16) | nvramWords[1];
        b = (nvramWords[2] << 16) | nvramWords[3];
        break;
    case 0x25:
    case 0x26:
        c = (nvramWords[3] << 16) | nvramWords[4];
        if (c < 0x02000000 || c >= 0x03000000) {
            SPIi_ReturnResult(command, SPI_RESULT_INVALID_PARAMETER);
            return;
        }
        a = ((nvramWords[0] & 0xff) << 16) | nvramWords[1];
        b = nvramWords[2];
        break;
    case 0x27:
    case 0x28:
        a = ((nvramWords[0] & 0xff) << 16) | nvramWords[1];
        break;
    }
    if (!SPIi_SetEntry(SPI_TYPE_NVRAM, command, 3, a, b, c)) {
        SPIi_ReturnResult(command, SPI_RESULT_EXCLUSIVE);
    }
}
#pragma pop
