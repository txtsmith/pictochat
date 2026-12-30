// flags: -O4,s
#include "include/nds/types.h"
#include "include/os_thread.h"
#include "include/os_message.h"
#include "include/pxi_fifo.h"
#include "include/rtc_sp_arm7.h"

// Start-up of the ARM7 real-time clock library: checks the clock's status, sets
// the day of the week right, switches to 24-hour time and starts the thread that
// answers the ARM9.

typedef struct RtcInitStatus1 {
    u16 reset : 1;
    u16 hour24 : 1;
    u16 unk2 : 2;
    u16 int1 : 1;
    u16 int2 : 1;
    u16 lowBattery : 1;
    u16 powerLost : 1;
    u16 rest : 8;
} RtcInitStatus1;

typedef struct RtcInitStatus2 {
    u16 intMode : 4;
    u16 unk4 : 2;
    u16 int2Enable : 1;
    u16 test : 1;
    u16 rest : 8;
} RtcInitStatus2;

typedef struct RtcInitStatus {
    RtcInitStatus1 s1;
    RtcInitStatus2 s2;
} RtcInitStatus;

// The date as the chip gives it, in BCD.
typedef struct RtcRawDate {
    u32 year : 8;
    u32 month : 5;
    u32 pad0 : 3;
    u32 day : 6;
    u32 pad1 : 2;
    u32 week : 3;
    u32 pad2 : 5;
} RtcRawDate;

#define RTC_RAW_DATE ((RtcRawDate *)0x02fffde8)
#define RTC_STACK_SIZE 0x100

extern u16 G_023169b0;                                  // 1 while starting, 2 when ready
extern struct { u8 unk_00[0x58]; BOOL busy; } G_02316b30;
extern OSMessageQueue G_023169b4;
extern OSMessage G_023169d4[4];
extern OSThread G_023169e4;
extern u8 G_02316a88[RTC_STACK_SIZE];

// Stubs to the functions in WRAM.
extern u32 FUN_022cd114(void);                          // OS_DisableInterrupts
extern u32 FUN_022cd124(u32 state);                     // OS_RestoreInterrupts
extern void FUN_022cd144(OSMessageQueue *mq, OSMessage *msgArray, s32 msgCount);   // OS_InitMessageQueue
extern void FUN_022cd154(void);                         // PXI_Init
extern void FUN_022cd164(int tag, void *callback);      // PXI_SetFifoRecvCallback
extern void FUN_022cd174(OSThread *thread, void (*func)(void *), void *arg, void *stack, u32 stackSize, u32 prio);  // OS_CreateThread
extern void FUN_022cd184(OSThread *thread);             // OS_WakeupThreadDirect
extern void FUN_022cd194(int mode);                     // EXIi_SelectRcnt
extern void FUN_022cd1a4(int mask, int data);           // EXIi_SetBitRcnt0L
extern void FUN_022cd1b4(u32 mask, void (*handler)(void));  // OS_SetIrqFunction
extern u32 FUN_022cd1c4(u32 mask);                      // OS_EnableIrqMask

extern void FUN_023004f1(void);                         // RTCi_PxiCallback
extern void FUN_023005a9(void *arg);                    // RTCi_TaskThread
extern void FUN_02300879(void);                         // RTCi_AlarmIntr

void RTC_Init(u32 prio)
{
    u32 state;
    RtcInitStatus st;
    u32 day, month, year, week;

    state = FUN_022cd114();
    if (G_023169b0) {
        FUN_022cd124(state);
        return;
    }
    G_023169b0 = 1;
    G_02316b30.busy = TRUE;
    FUN_022cd124(state);

    RTCi_ReadStatus1(&st.s1);
    RTCi_ReadStatus2(&st.s2);
    if (st.s1.powerLost || st.s1.lowBattery || st.s2.test) {
        st.s1.reset = 1;
        RTCi_WriteStatus1(&st.s1);
    }
    if (st.s1.int1 || st.s1.int2) {
        st.s2.intMode = 0;
        st.s2.int2Enable = 0;
        RTCi_WriteStatus2(&st.s2);
    }

    RTCi_ReadDateTime(RTC_RAW_DATE);
    day = RTCi_BcdToHex(RTC_RAW_DATE->day);
    month = RTCi_BcdToHex(RTC_RAW_DATE->month);
    year = RTCi_BcdToHex(RTC_RAW_DATE->year) + 2000;
    // Zeller: January and February count as months 13 and 14 of the year before.
    if (month == 1 || month == 2) {
        year--;
        month += 12;
    }
    week = (year + year / 4 - year / 100 + year / 400 + (13 * month + 8) / 5 + day) % 7;
    if (RTC_RAW_DATE->week != week) {
        RTC_RAW_DATE->week = week;
        RTCi_WriteDateTime(RTC_RAW_DATE);
    }
    RTCi_SetHourFormat(1);

    FUN_022cd144(&G_023169b4, G_023169d4, 4);
    G_023169b0 = 2;
    G_02316b30.busy = FALSE;
    FUN_022cd154();
    FUN_022cd164(5, FUN_023004f1);
    FUN_022cd174(&G_023169e4, FUN_023005a9, NULL, (void *)((u32)G_02316a88 + RTC_STACK_SIZE), RTC_STACK_SIZE, prio);
    FUN_022cd184(&G_023169e4);
    FUN_022cd194(0x8000);
    FUN_022cd1a4(0x40, 0);
    FUN_022cd1a4(0x100, 0x100);
    state = FUN_022cd114();
    FUN_022cd1b4(0x80, FUN_02300879);
    FUN_022cd1c4(0x80);
    FUN_022cd124(state);
}
