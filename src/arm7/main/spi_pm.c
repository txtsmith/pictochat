// flags: -O4,s
#include "include/spi_sp_arm7.h"
#include "include/nitro/pxi/fifo.h"
#include "include/os_wram_arm7.h"
#include "include/pxi_fifo.h"
#include "include/os_message.h"
#include "include/os_thread.h"
#include "include/nitro/snd/snd.h"
#include "include/nitro/mi/dma.h"
#include "include/nitro/os/systemCall.h"
#include "include/nitro/exi/exi.h"
#include "include/os_irq.h"
#include "include/spi_regs_arm7.h"

extern int G_0380494c;
#define pmLed G_0380494c        // the LED state set last
extern struct { u32 frame; int pattern; } G_03806edc;     // the blink pattern running

#pragma push
#pragma thumb on
#pragma dont_inline on

extern void FUN_03801e69(void *);
extern void FUN_03801eb5(PXIFifoTag tag, u32 data, BOOL err);

void SPI_Init(u32 prio)
{
    int i;

    if (spiWork.initialized) {
        return;
    }
    spiWork.initialized = 1;
    spiWork.busy = 0;
    spiWork.owner = SPI_TYPE_NONE;
    TP_Init();
    NVRAM_Init();
    MIC_Init();
    PM_Init();
    PXI_Init();
    PXI_SetFifoRecvCallback(6, FUN_03801eb5);
    PXI_SetFifoRecvCallback(9, FUN_03801eb5);
    PXI_SetFifoRecvCallback(8, FUN_03801eb5);
    PXI_SetFifoRecvCallback(4, FUN_03801eb5);
    FUN_022c7c8c(&spiWork.mq, spiWork.msgs, SPI_ENTRY_NUM);
    for (i = 0; i < SPI_ENTRY_NUM; i++) {
        FUN_022ca1a8(&spiWork.entry[i], 0, sizeof(SPIEntry));
    }
    spiWork.entryIndex = 0;
    spiWork.waitQueue.tail = NULL;
    spiWork.waitQueue.head = NULL;
    FUN_022c09e0(&spiWork.thread, FUN_03801e69, NULL, spiWork.stack + SPI_THREAD_STACK_SIZE / 4,
                 SPI_THREAD_STACK_SIZE, prio);
    FUN_022c0a20(&spiWork.thread);
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

void SPI_Lock(int id)
{
    u32 state;

    for (;;) {
        state = FUN_022c6f28();
        if (!spiWork.busy) break;
        FUN_022c0bbc(&spiWork.waitQueue);
        FUN_022c6f34(state);
    }
    spiWork.busy = 1;
    spiWork.owner = SPI_TYPE_ARM7;
    spiWork.lockId = id;
    FUN_022c6f34(state);
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

void SPI_Unlock(int id)
{
    u32 state;

    if (spiWork.busy && spiWork.owner == SPI_TYPE_ARM7 && spiWork.lockId == id) {
        state = FUN_022c6f28();
        spiWork.owner = SPI_TYPE_NONE;
        spiWork.busy = 0;
        spiWork.lockId = 0;
        FUN_022c6f34(state);
        FUN_022ca244(&spiWork.waitQueue);
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

void SPIi_ReturnResult(int command, int result)
{
    u32 data;
    PXIFifoTag tag;

    switch (command & 0x70) {
    case 0x00:
    case 0x10:
        tag = 6;
        break;
    case 0x40:
    case 0x50:
        tag = 9;
        break;
    case 0x60:
    case 0x70:
        tag = 8;
        break;
    case 0x20:
    case 0x30:
        tag = 4;
        break;
    }
    data = 0x03000000 | ((command & 0xff) | 0x80) << 8 | (result & 0xff);
    while (PXI_SendWordByFifo(tag, data, FALSE) < 0) {
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

BOOL SPIi_CheckException(int type)
{
    if (!spiWork.busy) {
        return TRUE;
    }
    return FALSE;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

void SPIi_GetException(int type)
{
    spiWork.busy = 1;
    spiWork.owner = type;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

void SPIi_ReleaseException(int type)
{
    if (spiWork.owner == type) {
        spiWork.owner = SPI_TYPE_NONE;
        spiWork.busy = 0;
        FUN_022ca244(&spiWork.waitQueue);
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

extern BOOL FUN_022ca0e0(OSMessageQueue *mq, OSMessage msg, s32 flags); // OS_SendMessage
typedef u8 *ArgList;   // word-aligned walk over the stacked arguments

#define ArgList_Start(ap, x) (ap = (u8 *)(((u32)&(x) & ~3) + 4))
#define ArgList_Next(ap, t) (ap += 4, *(t *)(ap - 4))

// The block without its first word: the argument store counts from here.
typedef struct SPIState { int busy; int owner; OSThread thread; u32 stack[0x80]; OSMessageQueue mq; OSMessage msgs[16]; SPIEntry entry[16]; u32 entryIndex; } SPIState;

BOOL SPIi_SetEntry(u32 type, u32 command, u16 num, ...)
{
    ArgList args;
    int i;
    u32 state;
    u32 index;

    if (num > 4) {
        return FALSE;
    }
    state = FUN_022c6f28();
    spiWork.entry[spiWork.entryIndex].type = type;
    spiWork.entry[spiWork.entryIndex].command = command;
    ArgList_Start(args, num);
    for (i = 0; i < num; i++) {
        ((SPIState *)&spiWork.busy)->entry[spiWork.entryIndex].arg[i] = ArgList_Next(args, u32);
    }
    index = spiWork.entryIndex;
    spiWork.entryIndex = (index + 1) & 0xf;
    FUN_022c6f34(state);
    return FUN_022ca0e0(&spiWork.mq, &spiWork.entry[index], OS_MESSAGE_NOBLOCK);
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

OSMessage SPIi_CheckEntry(void)
{
    OSMessage msg;
    return (OSMessage)FUN_022ca3cc(&spiWork.mq, &msg, OS_MESSAGE_NOBLOCK);
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

void SPIi_TaskThread(void *arg)
{
    SPIEntry *entry;

    for (;;) {
        FUN_022c7c98(&spiWork.mq, (OSMessage *)&entry, OS_MESSAGE_BLOCK);
        switch (entry->type) {
        case SPI_TYPE_TP:
            TP_ExecuteProcess(entry);
            break;
        case SPI_TYPE_MIC:
            MIC_ExecuteProcess(entry);
            break;
        case SPI_TYPE_PM:
            PM_ExecuteProcess(entry);
            break;
        case SPI_TYPE_NVRAM:
            NVRAM_ExecuteProcess(entry);
            break;
        }
    }
}
#pragma pop

#pragma push
#pragma thumb on

void SPIi_PxiCallback(PXIFifoTag tag, u32 data, BOOL err)
{
    if (err) {
        return;
    }
    switch (tag) {
    case 6:
        TP_AnalyzeCommand(data);
        break;
    case 9:
        MIC_AnalyzeCommand(data);
        break;
    case 8:
        PM_AnalyzeCommand(data);
        break;
    case 4:
        NVRAM_AnalyzeCommand(data);
        break;
    case 5:
    case 7:
        break;
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

extern u16 G_03806ea0[];

void PM_Init(void)
{
    int i;

    pmWork.vblankEnabled = 1;
    pmWork.sleeping = 0;
    for (i = 0; i < SPI_PXI_WORD_NUM; i++) {
        G_03806ea0[i] = 0;
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

void PM_AnalyzeCommand(u32 data)
{
    int i;
    u16 command;

    if (data & SPI_PXI_START) {
        for (i = 0; i < SPI_PXI_WORD_NUM; i++) {
            G_03806ea0[i] = 0;
        }
    }
    G_03806ea0[SPI_PXI_INDEX(data)] = data;
    if (data & SPI_PXI_END) {
        command = SPI_PXI_COMMAND(pmWork.command[0]);
        switch (command) {
        case 0x60:
            while (PXI_SendWordByFifo(8, 0x0300e000, FALSE) < 0) {
            }
            break;
        case 0x62:
            if (!SPIi_SetEntry(SPI_TYPE_PM, command, 2, pmWork.command[0] & 0xff, pmWork.command[1])) {
                PMi_ReturnResult(command, 0xffff, TRUE);
            }
            break;
        case 0x61:
            if (!SPIi_SetEntry(SPI_TYPE_PM, command, 2, pmWork.command[0] & 0xff, pmWork.command[1])) {
                PMi_ReturnResult(command, 0xffff, TRUE);
            }
            break;
        default:
            PMi_ReturnResult(command, 1, FALSE);
            break;
        }
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

void PM_ExecuteProcess(SPIEntry *entry)
{
    u32 state;
    u32 number;
    u32 param;

    state = FUN_022c6f28();
    if (!SPIi_CheckException(SPI_TYPE_PM)) {
        FUN_022c6f34(state);
        PMi_ReturnResult((u16)entry->command, 0xffff, TRUE);
        return;
    }
    SPIi_GetException(SPI_TYPE_PM);
    FUN_022c6f34(state);
    switch (entry->command) {
    case 0x62:
        while (PXI_SendWordByFifo(8, 0x0300e200, FALSE) < 0) {
        }
        pmWork.sleeping = 1;
        PMi_DoSleep(entry->arg[0] & 0x1f, entry->arg[1], entry->arg[0] & 0xc0);
        break;
    case 0x61:
        pmWork.sleeping = 2;
        number = entry->arg[0];
        param = entry->arg[1];
        if (number == 14) {
            while (PXI_SendWordByFifo(8, 0x0300e100, FALSE) < 0) {
            }
        }
        PMi_ReturnResult(0x61, PMi_ExecuteUtility(number, param), FALSE);
        break;
    case 0x64:
        PMi_SetLED(entry->arg[0]);
        break;
    default:
        PMi_ReturnResult((u16)entry->command, 1, FALSE);
        break;
    }
    SPIi_ReleaseException(SPI_TYPE_PM);
}
#pragma pop

void PMi_ReturnResult(int a0, int a1, int a2)
{
    while ((PXI_SendWordByFifo(8, (((128 | ((u8)a0)) << 8) | 0x3000000) | ((u8)a1), a2)) < 0) {
    }
}

void PMi_SendNotice(int a0, int a1)
{
    while ((PXI_SendWordByFifo(8, ((a0 << 8) & 0x7f00) | ((u8)a1), 0)) != 0) {
    }
}

#pragma push
#pragma thumb on

#define SPI_Wait() while (REG_SPICNT & 0x80) {}

void PMi_SendByte(u32 data)
{
    REG_SPIDATA = (u8)data;
    SPI_Wait();
}
#pragma pop

#pragma push
#pragma thumb on

#define SPICNT_PM_BYTE 0x8002
#define SPICNT_PM_HOLD 0x8802
#define SPICNT_CODEC_SELECT 0x8202

u8 PMi_GetRegister(u32 reg)
{
    SPI_Wait();
    REG_SPICNT = SPICNT_CODEC_SELECT;
    REG_SPICNT = SPICNT_PM_HOLD;
    PMi_SendByte((u8)(reg | 0x80));
    REG_SPICNT = SPICNT_PM_BYTE;
    REG_SPIDATA = 0;
    SPI_Wait();
    return (u16)(REG_SPIDATA & 0xff);
}
#pragma pop

#pragma push
#pragma thumb on

void PMi_SetControl(u32 bits)
{
    int value = PMi_GetRegister(0);

    value |= bits;
    PMi_SetRegister(0, value);
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

void PMi_ResetControl(u32 bits)
{
    u8 value = PMi_GetRegister(0);

    value &= ~bits;
    PMi_SetRegister(0, value);
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

u16 PMi_ExecuteUtility(u32 number, u16 param)
{
    switch (number) {
    case 1:
        PM_SetLEDPattern(1);
        PMi_SetLED(1);
        break;
    case 2:
        PM_SetLEDPattern(3);
        PMi_SetLED(3);
        break;
    case 3:
        PM_SetLEDPattern(2);
        PMi_SetLED(2);
        break;
    case 4:
        PMi_SetControl(4);
        break;
    case 5:
        PMi_ResetControl(4);
        break;
    case 6:
        PMi_SetControl(8);
        break;
    case 7:
        PMi_ResetControl(8);
        break;
    case 8:
        PMi_SetControl(0xc);
        break;
    case 9:
        PMi_ResetControl(0xc);
        break;
    case 10:
        PMi_SetControl(1);
        break;
    case 11:
        PMi_ResetControl(1);
        break;
    case 14:
        SND_BeginSleep();
        FUN_022c6f28();
        PMi_SetControl(0x40);
        FUN_022ca8cc();
        break;
    case 15:
        switch (param) {
        case 0:
            return PMi_GetRegister(1) & 1;
        case 3:
            return PMi_GetRegister(0) & 0xc;
        case 4:
            return PMi_GetRegister(0) & 1;
        case 5:
            return 0;
        case 6:
            return PMi_GetRegister(2) & 1;
        case 7:
            return PMi_GetRegister(3) & 3;
        case 8:
            return PM_GetLEDPattern();
        default:
            return 2;
        }
    case 16:
        PMi_SetRegister(2, (u8)(param & 1));
        break;
    case 17:
        PMi_SetRegister(3, (u8)(param & 3));
        break;
    case 18:
        PM_SetLEDPattern(param);
        break;
    case 19:
        return PMi_GetRegister(param);
    case 20:
        PMi_SetRegister((u8)(param >> 8), (u8)param);
        break;
    case 21:
        PMi_ResetSystem();
        break;
    }
    return 0;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

void PMi_SetLED(int led)
{
    switch (led) {
    case 1:
        PMi_ResetControl(0x10);
        break;
    case 3:
        PMi_SetControl(0x30);
        break;
    case 2:
        PMi_ResetControl(0x20);
        PMi_SetControl(0x10);
        break;
    default:
        FUN_022c09ac();
        break;
    }
    pmLed = led;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

void PM_SetAmp(BOOL on)
{
    if (on) {
        PMi_SetControl(1);
    } else {
        PMi_ResetControl(1);
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

extern u32 G_03806ecc[4];

#define REG_DMA_CNT(ch) (*(volatile u32 *)(0x040000b8 + (ch) * 12))
#define REG_ROMCTRL (*(volatile u32 *)0x040001a4)

void PMi_StopDma(void)
{
    u32 i;

    for (i = 0; i <= 3; i++) {
        G_03806ecc[i] = REG_DMA_CNT(i);
        if ((REG_DMA_CNT(i) & 0x30000000) == 0x20000000) {
            while (REG_ROMCTRL & 0x80000000) {
            }
        } else if (!(REG_DMA_CNT(i) & 0x02000000)) {
            MI_WaitDma(i);
        } else {
            MI_StopDma(i);
        }
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

extern struct { u16 command[16]; int sleeping; } pmCommandBlock_03806ea0;

#define pmCommandBlock pmCommandBlock_03806ea0
#define REG_IME (*(volatile u16 *)0x04000208)
#define REG_KEYCNT (*(volatile u16 *)0x04000132)
#define REG_RCNT (*(volatile u16 *)0x04000134)

void PMi_DoSleep(u32 trigger, u32 keys, u32 backlight)
{
    u16 prev;
    u32 lcd1;
    u32 lcd2;
    u32 state;
    OSIrqMask mask;
    u32 power;
    u16 rcnt;
    BOOL sio = FALSE;
    u16 ime;

    ime = REG_IME;
    REG_IME = 0;
    state = FUN_022c6f28();
    mask = FUN_022caad8(0x01ffffff);
    power = PMi_GetRegister(0);
    PM_SetLEDPattern(2);
    PMi_SetLED(2);
    PMi_SetLED(2);
    SND_BeginSleep();
    if (trigger & 1) {
        REG_KEYCNT = keys | 0x4000;
        FUN_022c09f8(0x1000);
    }
    if (trigger & 4) {
        FUN_022c09f8(0x400000);
    }
    if (trigger & 2) {
        rcnt = REG_RCNT;
        sio = TRUE;
        EXIi_SelectRcnt(0x8000);
        EXIi_SetBitRcnt0L(0x40, 0);
        EXIi_SetBitRcnt0L(0x100, 0x100);
        FUN_022c09f8(0x80);
    }
    if (trigger & 8) {
        FUN_022c09f8(0x100000);
    }
    if (trigger & 0x10) {
        FUN_022c09f8(0x2000);
    }
    PMi_StopDma();
    FUN_022c6f34(state);
    prev = REG_IME;
    REG_IME = 1;
    SVC_Sleep();
    PMi_SetRegister(0, power);
    lcd1 = backlight & 0x40 ? 6 : 7;
    lcd2 = backlight & 0x80 ? 4 : 5;
    PMi_ExecuteUtility(lcd1, 0);
    PMi_ExecuteUtility(lcd2, 0);
    if (sio) {
        REG_RCNT = rcnt;
    }
    SND_EndSleep();
    pmCommandBlock.sleeping = 0;
    PMi_SendNotice(0x63, 0);
    FUN_022c6f28();
    FUN_022c0a38(mask);
    FUN_022c6f34(state);
    prev = REG_IME;
    REG_IME = ime;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

extern PMLedPattern G_03804950[];

#define pmLedPatterns G_03804950

extern u64 FUN_022c7a44(u64 v, int n);
extern u64 FUN_022c7a44(u64 a, int shift); // _ll_ushr through its veneer

void PM_SelfBlinkProc(void)
{
    int pattern = G_03806edc.pattern;
    int led;

    if (pattern == 0) {
        if (SPIi_SetEntry(SPI_TYPE_PM, 100, 1, 1)) {
            PM_SetLEDPattern(1);
        }
    } else if (pattern < 4) {
        if (pattern != pmLed) {
            SPIi_SetEntry(SPI_TYPE_PM, 100, 1, pattern);
        }
    } else {
        const PMLedPattern *p = &pmLedPatterns[pattern - 4];
        u64 mask = FUN_022c7a44(0x8000000000000000ULL, (int)FUN_022cab94(G_03806edc.frame, p->frames));
        led = (p->bits & mask) ? 1 : 2;
        if (++G_03806edc.frame >= p->steps * p->frames) {
            G_03806edc.frame = 0;
        }
        if (led != pmLed) {
            SPIi_SetEntry(SPI_TYPE_PM, 100, 1, led);
        }
    }
}
#pragma pop

#pragma push
#pragma thumb on

void PM_SetLEDPattern(int pattern)
{
    if (pattern <= 15) {
        G_03806edc.pattern = pattern;
        G_03806edc.frame = 0;
    }
}
#pragma pop

#pragma push
#pragma thumb on

int PM_GetLEDPattern(void)
{
    return G_03806edc.pattern;
}
#pragma pop
