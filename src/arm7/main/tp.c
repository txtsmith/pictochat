// flags: -O4,s
#include "include/spi_sp_arm7.h"
#include "include/spi_regs_arm7.h"
#include "include/os_wram_arm7.h"
#include "include/os_valarm.h"
#include "include/nitro/exi/exi.h"

#pragma push
#pragma thumb on

#define SPI_WaitBusy() while (REG_SPICNT & 0x80) {}

extern u16 tpWords_03806f08[16];

#define tpWords tpWords_03806f08

void TP_Init(void)
{
    int i;

    tpWork.status = 0;
    tpWork.range = 20;
    tpWork.rangeMin = 20;
    for (i = 0; i < SPI_PXI_WORD_NUM; i++) {
        tpWords[i] = 0;
    }
    if (!FUN_022cb534()) {
        FUN_022cb540();
    }
    for (i = 0; i < 4; i++) {
        FUN_022cb54c(&tpWork.alarm[i]);
        FUN_022cb558(&tpWork.alarm[i], 0x54505641);
    }
    SPI_WaitBusy();
    REG_SPICNT = 0x8a01;
    REG_SPIDATA = 0x84;
    SPI_WaitBusy();
    TPi_SendDummyInit();
    REG_SPICNT = 0x8201;
    TPi_SendDummyInit();
}
#pragma pop

void TPi_SendDummyInit(void)
{
    REG_SPIDATA = 0;
    while (((REG_SPICNT) & 128) != 0) {
    }
}

#pragma push
#pragma thumb on

void TP_AnalyzeCommand(u32 data)
{
    int i;
    u16 command;
    u16 number;

    if (data & SPI_PXI_START) {
        for (i = 0; i < SPI_PXI_WORD_NUM; i++) {
            tpWords[i] = 0;
        }
    }
    tpWords[SPI_PXI_INDEX(data)] = data;
    if (!(data & SPI_PXI_END)) {
        return;
    }
    command = SPI_PXI_COMMAND(tpWork.command[0]);
    switch (command) {
    case 3:
        number = tpWork.command[0] & 0xff;
        if (number == 0) {
            SPIi_ReturnResult(3, SPI_RESULT_INVALID_PARAMETER);
            return;
        }
        tpWork.range = number;
        tpWork.rangeMin = number;
        SPIi_ReturnResult(3, SPI_RESULT_SUCCESS);
        break;
    case 0:
        if (!SPIi_SetEntry(SPI_TYPE_TP, command, 0)) {
            SPIi_ReturnResult(command, SPI_RESULT_EXCLUSIVE);
        }
        break;
    case 1:
        if (tpWork.status != 0) {
            SPIi_ReturnResult(command, SPI_RESULT_ILLEGAL_STATUS);
            return;
        }
        number = tpWork.command[0] & 0xff;
        if (number == 0 || number > 4) {
            SPIi_ReturnResult(command, SPI_RESULT_INVALID_PARAMETER);
            return;
        }
        if (tpWork.command[1] >= 0x107) {
            SPIi_ReturnResult(command, SPI_RESULT_INVALID_PARAMETER);
            return;
        }
        if (!SPIi_SetEntry(SPI_TYPE_TP, command, 2, number, tpWork.command[1])) {
            SPIi_ReturnResult(command, SPI_RESULT_EXCLUSIVE);
            return;
        }
        tpWork.status = 1;
        break;
    case 2:
        if (tpWork.status != 2) {
            SPIi_ReturnResult(command, SPI_RESULT_ILLEGAL_STATUS);
            return;
        }
        if (!SPIi_SetEntry(SPI_TYPE_TP, command, 0)) {
            SPIi_ReturnResult(command, SPI_RESULT_EXCLUSIVE);
            return;
        }
        tpWork.status = 3;
        break;
    default:
        SPIi_ReturnResult(command, SPI_RESULT_INVALID_COMMAND);
        break;
    }
}
#pragma pop

#pragma push
#pragma thumb on

extern void FUN_03803331(void *arg);
extern struct { u16 command[16]; int status; int range; int rangeMin; OSVAlarm alarm[4]; s16 vcount[4]; } tpAlarms_03806f08;

void TP_ExecuteProcess(SPIEntry *entry)
{
    SPITpBuffer sample;
    u16 spread;
    int s;
    u32 state;
    u32 i;
    u16 vcount;

    switch (entry->command) {
    case 16:
        if (tpWork.status != 2) {
            return;
        }
    case 0:
        state = FUN_022c6f28();
        if (!SPIi_CheckException(SPI_TYPE_TP)) {
            FUN_022c6f34(state);
            SPIi_ReturnResult((u16)entry->command, SPI_RESULT_EXCLUSIVE);
            return;
        }
        SPIi_GetException(SPI_TYPE_TP);
        FUN_022c6f34(state);
        TP_ExecSampling(&sample.data, tpWork.range, &spread);
        s = spread;
        if (!sample.data.touch) {
            tpWork.unstableCount = 0;
            tpWork.stableCount = 0;
        } else if (sample.data.validity) {
            tpWork.stableCount = 0;
            tpWork.unstableCount++;
            if (tpWork.unstableCount >= 4) {
                tpWork.unstableCount = 0;
                if (tpWork.range < 35) {
                    tpWork.range++;
                }
            }
        } else {
            tpWork.unstableCount = 0;
            if (s >= tpWork.range >> 1) {
                tpWork.stableCount = 0;
            } else {
                tpWork.stableCount++;
                if (tpWork.stableCount >= 4) {
                    tpWork.stableCount = 0;
                    if (tpWork.range > tpWork.rangeMin) {
                        tpWork.range--;
                        tpWork.unstableCount = 3;
                    }
                }
            }
        }
        SPI_TP_SHARED[0] = sample.half[0];
        SPI_TP_SHARED[1] = sample.half[1];
        if (entry->command == 0) {
            SPIi_ReturnResult((u16)entry->command, SPI_RESULT_SUCCESS);
        } else {
            SPIi_ReturnResult((u16)entry->command, (u16)(entry->arg[0] & 0xff));
        }
        SPIi_ReleaseException(SPI_TYPE_TP);
        break;
    case 1:
        if (tpWork.status == 1) {
            for (i = 0; i < entry->arg[0]; i++) {
                vcount = FUN_022cab94(entry->arg[1] + (u32)FUN_022cab94(i * 0x107, entry->arg[0]), 0x107) >> 32;
                if (vcount >= 200 && vcount < 215) {
                    vcount = 215;
                }
                tpAlarms_03806f08.vcount[i] = vcount;
                FUN_022cb888(&tpWork.alarm[i], tpAlarms_03806f08.vcount[i], 10, FUN_03803331, (void *)i);
            }
            SPIi_ReturnResult((u16)entry->command, SPI_RESULT_SUCCESS);
            tpWork.status = 2;
        } else {
            SPIi_ReturnResult((u16)entry->command, SPI_RESULT_ILLEGAL_STATUS);
        }
        break;
    case 2:
        if (tpWork.status == 3) {
            FUN_022cb894(0x54505641);
            SPIi_ReturnResult((u16)entry->command, SPI_RESULT_SUCCESS);
            tpWork.status = 0;
        } else {
            SPIi_ReturnResult((u16)entry->command, SPI_RESULT_ILLEGAL_STATUS);
        }
        break;
    }
}
#pragma pop

#pragma push
#pragma thumb on

void TP_VAlarmHandler(void *arg)
{
    SPITpBuffer sample;

    if (!SPIi_SetEntry(SPI_TYPE_TP, 16, 1, arg)) {
        sample.data.validity = 3;
        SPI_TP_SHARED[0] = sample.half[0];
        SPI_TP_SHARED[1] = sample.half[1];
        SPIi_ReturnResult(16, (u16)((u32)arg & 0xff));
    }
}
#pragma pop

#pragma push
#pragma thumb on

int TPi_CheckPenDown(void)
{
    int v17, v15;
    EXIi_SelectRcnt(0x8000);
    while (((REG_SPICNT) & 128) != 0) {
    }
    REG_SPICNT = 0x8a01;
    REG_SPIDATA = 132;
    while (((REG_SPICNT) & 128) != 0) {
    }
    TPi_SendDummy();
    REG_SPICNT = 0x8201;
    TPi_SendDummy();
    if ((tpLastDown) == 0) {
        if ((64 & (REG_EXTKEYIN)) == 0) {
            return 1;
        }
        v17 = 0;
    } else {
        if ((64 & (REG_EXTKEYIN)) == 0) {
            v15 = 1;
        } else {
            REG_SPICNT = 0x8a01;
            REG_SPIDATA = 132;
            while (((REG_SPICNT) & 128) != 0) {
            }
            TPi_SendDummy();
            REG_SPICNT = 0x8201;
            TPi_SendDummy();
            v15 = (64 & (REG_EXTKEYIN)) != 0 ? 0 : 2;
        }
        v17 = v15;
    }
    return v17;
}
#pragma pop

#pragma push
#pragma dont_inline on
void TPi_SendDummy(void)
{
    REG_SPIDATA = 0;
    while (((REG_SPICNT) & 128) != 0) {
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma always_inline on

#define REG_SPICNT (*(volatile u16 *)0x040001c0)
#define REG_SPIDATA (*(volatile u16 *)0x040001c2)

static inline void SpiWait(void)
{
    while (REG_SPICNT & 0x80) {
    }
}

static inline u16 SpiReceive(void)
{
    SpiWait();
    return (u16)(REG_SPIDATA & 0xff);
}

// Samples one touch screen axis five times. Returns 0 when three samples lie within range of
// each other, otherwise the bit that marks this axis as unsure (1 for axis 0, 2 for the other).
int TPi_SampleAxis(u16 *value, int range, int axis, u16 *spread)
{
    int sample[5];
    int bit;
    int i;
    int j;
    int k;
    int max;
    int d;
    u32 command;

    if (axis == 0) {
        command = 0xd1;
        bit = 1;
    } else {
        command = 0x91;
        bit = 2;
    }
    SpiWait();
    REG_SPICNT = 0x8a01;
    command &= 0xff;
    REG_SPIDATA = command;
    SpiWait();
    for (i = 0; i < 5; i++) {
        REG_SPIDATA = 0;
        sample[i] = SpiReceive() << 8;
        REG_SPIDATA = (u16)command;
        sample[i] |= SpiReceive();
        sample[i] = (sample[i] & 0x7ff8) >> 3;
    }
    REG_SPICNT = 0x8201;
    TPi_SendDummy();
    max = 0;
    for (i = 0; i < 4; i++) {
        for (j = i + 1; j < 5; j++) {
            d = sample[i] - sample[j];
            if (d < 0) {
                d = -d;
            }
            if (d > max) {
                max = d;
            }
        }
    }
    *spread = max;
    for (i = 0; i < 3; i++) {
        for (j = i + 1; j < 4; j++) {
            d = sample[i] - sample[j];
            if (d < 0) {
                d = -d;
            }
            if (d <= range) {
                for (k = j + 1; k < 5; k++) {
                    d = sample[i] - sample[k];
                    if (d < 0) {
                        d = -d;
                    }
                    if (d <= range) {
                        *value = (((sample[i] << 1) + sample[j] + sample[k]) >> 2) & ~7;
                        return 0;
                    }
                }
            }
        }
    }
    *value = ((sample[0] + sample[4]) >> 1) & ~7;
    return bit;
}
#pragma pop

#pragma push
#pragma thumb on

void TP_ExecSampling(SPITpData *data, int range, u16 *spread)
{
    int pen;
    int i;
    u16 value;
    u16 spreadX;
    u16 spreadY;

    *spread = 0;
    if (range < 0) {
        range = -range;
    }
    pen = TPi_CheckPenDown();
    if (pen == 0) {
        data->x = 0;
        data->y = 0;
        data->touch = 0;
        data->validity = 3;
        tpLastDown = 0;
        return;
    }
    data->validity = TPi_SampleAxis(&value, range, 0, &spreadX);
    data->x = value;
    if (TPi_SampleAxis(&value, range, 1, &spreadY) == 2) {
        data->validity |= 2;
    }
    data->y = value;
    REG_SPICNT = 0x8a01;
    for (i = 0; i < 12; i++) {
        TPi_SendDummy();
    }
    REG_SPICNT = 0x8201;
    TPi_SendDummy();
    if (pen == 2) {
        data->validity = 3;
    }
    switch (TPi_CheckPenDown()) {
    case 2:
        data->touch = 1;
        data->validity = 3;
        tpLastDown = 0;
        break;
    case 1:
        data->touch = 1;
        tpLastDown = 1;
        *spread = spreadX >= spreadY ? spreadX : spreadY;
        break;
    case 0:
        data->touch = 0;
        tpLastDown = 0;
        break;
    default:
        FUN_022c09ac();
        break;
    }
}
#pragma pop
