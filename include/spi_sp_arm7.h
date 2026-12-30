// ARM7 side of the SPI bus: the thread that runs touch screen, microphone,
// firmware flash and power management requests, and the four drivers behind it.
// Requests come from the ARM9 over PXI (tags 6, 9, 4 and 8), are queued as
// SPIEntry messages by the PXI callbacks and carried out by the thread.
//
// The code runs from its WRAM copy (load address + 0x01537a90), so callback
// addresses in the ROM are run addresses.
#ifndef SPI_SP_ARM7_H
#define SPI_SP_ARM7_H

#include "include/nds/types.h"
#include "include/spi_regs_arm7.h"
#include "include/os_wram_arm7.h"
#include "include/os_message.h"
#include "include/os_thread.h"
#include "include/os_valarm.h"
#include "include/pxi_fifo.h"

#ifdef __cplusplus
extern "C" {
#endif

// Which driver a request is for (SPIEntry.type, and who holds the bus).
enum {
    SPI_TYPE_TP = 0,
    SPI_TYPE_NVRAM = 1,
    SPI_TYPE_MIC = 2,
    SPI_TYPE_PM = 3,
    SPI_TYPE_ARM7 = 4,
    SPI_TYPE_NONE = 5
};

// Result codes sent back to the ARM9.
enum {
    SPI_RESULT_SUCCESS = 0,
    SPI_RESULT_INVALID_COMMAND = 1,
    SPI_RESULT_INVALID_PARAMETER = 2,
    SPI_RESULT_ILLEGAL_STATUS = 3,
    SPI_RESULT_EXCLUSIVE = 4
};

// A PXI word: bit 25 starts a request, bit 24 ends it, bits 16-19 say which
// halfword of the request it is. The first halfword is command << 8 | data.
#define SPI_PXI_START       0x02000000
#define SPI_PXI_END         0x01000000
#define SPI_PXI_INDEX(data) (((data) & 0x000f0000) >> 16)
#define SPI_PXI_COMMAND(w)  (((w) & 0xff00) >> 8)
#define SPI_PXI_WORD_NUM    16

#define SPI_THREAD_STACK_SIZE 0x200
#define SPI_ENTRY_NUM         16

typedef struct SPIEntry {
    u32 type;                               // 0x00
    u32 command;                            // 0x04
    u32 arg[4];                             // 0x08
} SPIEntry;

typedef struct SPIWork {
    u16 initialized;                        // 0x000
    u16 pad_002;
    int busy;                               // 0x004: someone holds the bus
    int owner;                              // 0x008: SPI_TYPE_*
    OSThread thread;                        // 0x00c
    u32 stack[SPI_THREAD_STACK_SIZE / 4];   // 0x0b0
    OSMessageQueue mq;                      // 0x2b0
    OSMessage msgs[SPI_ENTRY_NUM];          // 0x2d0
    SPIEntry entry[SPI_ENTRY_NUM];          // 0x310
    u32 entryIndex;                         // 0x490
    OSThreadQueue waitQueue;                // 0x494: threads in SPI_Lock
    int lockId;                             // 0x49c
} SPIWork;

extern SPIWork G_038069fc;
#define spiWork G_038069fc

// Power management state.
typedef struct PMSpWork {
    int vblankEnabled;                      // 0x00: run the LED pattern each V-blank
    u16 command[SPI_PXI_WORD_NUM];          // 0x04
    int sleeping;                           // 0x24
    u8 unk_28[8];
    u32 dmaCnt[4];                          // 0x30
    u32 ledFrame;                           // 0x40
    int ledPattern;                         // 0x44
    u16 nvramCommand[SPI_PXI_WORD_NUM];     // 0x48: the firmware flash driver's words
} PMSpWork;

extern PMSpWork G_03806e9c;
#define pmWork G_03806e9c
extern u16 G_03806ee4[SPI_PXI_WORD_NUM];
#define nvramCommand G_03806ee4

// LED blink patterns 4 and up: one bit per step, `frames` V-blanks long each.
typedef struct PMLedPattern {
    u64 bits;
    u16 steps;
    u16 frames;
} PMLedPattern;

// Touch screen.
typedef struct SPITpData {
    u32 x : 12;
    u32 y : 12;
    u32 touch : 1;
    u32 validity : 2;
    u32 reserved : 5;
} SPITpData;

typedef union SPITpBuffer {
    SPITpData data;
    u16 half[2];
} SPITpBuffer;

#define SPI_TP_SHARED ((u16 *)0x02ffffaa)   // the sample the ARM9 reads

typedef struct TPSpWork {
    u8 stableCount;                         // 0x00
    u8 unstableCount;                       // 0x01
    u8 pad_02[2];
    u16 command[SPI_PXI_WORD_NUM];          // 0x04
    int status;                             // 0x24: 0 idle, 1 starting, 2 auto, 3 stopping
    int range;                              // 0x28: how far samples may differ
    int rangeMin;                           // 0x2c
    OSVAlarm alarm[4];                      // 0x30
    u16 vcount[4];                          // 0xd0
} TPSpWork;

extern TPSpWork G_03806f04;
#define tpWork G_03806f04
extern u16 G_03806fdc;                      // the pen was down last time
#define tpLastDown G_03806fdc

// Microphone.
typedef struct MICSpWork {
    u16 command[SPI_PXI_WORD_NUM];          // 0x00
    int status;                             // 0x20: 0 idle, 1 starting, 2 auto, 3/4 stopping
    u16 flags;                              // 0x24: 1 = 12 bit, 2 = signed, 4 = wait, 0x10 = loop
    u16 type;                               // 0x26: flags & 7
    u8 *buffer;                             // 0x28
    u32 position;                           // 0x2c
    u32 size;                               // 0x30
    u16 timerCount;                         // 0x34
    u16 timerPrescale;                      // 0x36
    u16 pending;                            // 0x38: the low byte of a pair of 8 bit samples
    u16 sample;                             // 0x3a
} MICSpWork;

extern MICSpWork G_03806fe0;
#define micWork G_03806fe0
#define SPI_MIC_LAST_ADDRESS (*(u32 *)0x02ffff90)
#define SPI_MIC_LAST_SAMPLE  (*(u16 *)0x02ffff94)

// spi_sp
void SPI_Init(u32 prio);
void SPI_Lock(int id);
void SPI_Unlock(int id);
void SPIi_ReturnResult(int command, int result);                 // answers the ARM9 on the command's PXI tag
BOOL SPIi_CheckException(int type);                                // the bus is free
void SPIi_GetException(int type);                                // takes the bus
void SPIi_ReleaseException(int type);                                // releases it
BOOL SPIi_SetEntry(u32 type, u32 command, u16 num, ...);     // queues a request with num arguments
OSMessage SPIi_CheckEntry(void);                               // the next request, without removing it
void SPIi_TaskThread(void *arg);                               // the thread

// power management
void PM_Init(void);
void PM_AnalyzeCommand(u32 data);
void PM_ExecuteProcess(SPIEntry *entry);
void PMi_ReturnResult(int command, int result, int err);
void PMi_SendNotice(int command, int data);
void PMi_SendByte(u32 data);                                // sends the last byte of a transfer
u8 PMi_GetRegister(u32 reg);                                   // reads a register
void PMi_SetControl(u32 bits);                                // sets bits of register 0
void PMi_ResetControl(u32 bits);                                // clears them
u16 PMi_ExecuteUtility(u32 number, u16 param);                    // the PM_UTIL_* requests
void PMi_SetLED(int led);
void PM_SetAmp(BOOL on);
void PMi_StopDma(void);                                    // stops all DMA channels
void PMi_DoSleep(u32 trigger, u32 keys, u32 backlight);    // sleep until a trigger
void PM_SelfBlinkProc(void);                                    // steps the LED pattern
void PM_SetLEDPattern(int pattern);
int PM_GetLEDPattern(void);
void PMi_SetRegister(u32 reg, u32 data);                       // writes a register
void PMi_ResetSystem(void);                                    // turns the console off

// firmware flash
void NVRAM_Init(void);
void NVRAM_AnalyzeCommand(u32 data);
void NVRAM_ExecuteProcess(SPIEntry *entry);
BOOL NVRAMi_IsReadable(void);                                    // no write is in progress
BOOL NVRAMi_IsWritable(void);                                    // and writing is enabled
void NVRAM_WriteEnable(void);
void NVRAMi_SendByte(u32 data);
void NVRAM_WriteDisable(void);
void NVRAM_ReadStatusRegister(u8 *status);
void NVRAM_ReadDataBytes(u32 address, u32 size, u8 *dst);
void NVRAMi_ReceiveByte(void);
void NVRAM_ReadDataBytesAtHigherSpeed(u32 address, u32 size, u8 *dst);
void NVRAM_PageWrite(u32 address, u32 size, const u8 *src);
void NVRAM_PageProgram(u32 address, u32 size, const u8 *src);
void NVRAM_PageErase(u32 address);
void NVRAM_SectorErase(u32 address);
void NVRAM_DeepPowerDown(void);
void NVRAM_ReleaseFromDeepPowerDown(void);
void NVRAM_ChipErase(void);
void NVRAM_ReadSiliconId(u8 *id);
void NVRAM_SoftwareReset(void);

// touch screen
void TP_Init(void);
void TPi_SendDummyInit(void);
void TP_AnalyzeCommand(u32 data);
void TP_ExecuteProcess(SPIEntry *entry);
void TP_VAlarmHandler(void *arg);                               // V-count alarm
int TPi_CheckPenDown(void);                                     // pen state: 0 up, 1 down, 2 unsure
void TPi_SendDummy(void);
int TPi_SampleAxis(u16 *value, int range, int axis, u16 *spread);
void TP_ExecSampling(SPITpData *data, int range, u16 *spread);

// microphone
void MIC_Init(void);
void MIC_AnalyzeCommand(u32 data);
BOOL MICi_SetSamplingRate(u32 ticks);
void MIC_ExecuteProcess(SPIEntry *entry);
void MICi_TimerHandler(void);                                    // timer 3 interrupt
u16 MIC_ExecSampling8(void);                                     // 8 bit sample
u16 MICi_ReceiveByte(void);
u16 MIC_ExecSampling12(void);                                     // 12 bit sample

// The microphone's interrupt runs above the others: these swap the IRQ
// handler for one that lets it nest.
void MICi_SetIrqFunction(u32 mask, void *handler);
void MIC_EnableMultipleInterrupt(void);
void MIC_DisableMultipleInterrupt(void);

// Thumb-to-ARM veneers of this code.
void FUN_022ca1a8(void *dst, int value, u32 size);          // memset
void FUN_022ca244(OSThreadQueue *queue);                    // OS_WakeupThread
BOOL FUN_022ca3cc(OSMessageQueue *mq, OSMessage *msg, s32 flags);   // OS_ReadMessage
void FUN_022ca8cc(void);                                    // OS_HaltForever
OSIrqMask FUN_022caad8(OSIrqMask mask);                     // OS_DisableIrqMask
u64 FUN_022cab94(u32 a, u32 b);                             // _u32_div_f: quotient, remainder in the high word
BOOL FUN_022cb534(void);                                    // OS_IsVAlarmAvailable
void FUN_022cb540(void);                                    // OS_InitVAlarm
void FUN_022cb54c(OSVAlarm *alarm);                         // OS_CreateVAlarm
void FUN_022cb558(OSVAlarm *alarm, u32 tag);                // OS_SetVAlarmTag
void FUN_022cb888(OSVAlarm *alarm, s16 count, s16 delay, OSVAlarmHandler handler, void *arg);   // OS_SetPeriodicVAlarm
void FUN_022cb894(u32 tag);                                 // OS_CancelVAlarms

#ifdef __cplusplus
}
#endif

#endif // SPI_SP_ARM7_H
