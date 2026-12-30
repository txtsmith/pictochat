// flags: -O4,p
#include "include/sleep.h"
#include "include/rtc.h"
#include "include/nitro/rtc/rtc.h"
#include "include/system_state.h"
#include "include/nitro/gx/gx.h"
#include "include/nitro/spi/pm.h"
#include "include/sys_sync.h"
#include "include/nitro/ctrdg/ctrdg.h"
#include "include/nitro/os/system.h"
#include "include/nitro/os/interrupt.h"

#pragma push
#pragma optimize_for_size on

void Sleep_Init(void)
{
    SleepState *state = &G_0238eda0;

    state->flags = 0;
    state->onSleep = NULL;
    state->onWake = NULL;
    state->alarmStatus = RTC_ALARM_STATUS_OFF;
    RTC_SetAlarmStatus(RTC_ALARM_CHAN_1, &G_0238eda0.alarmStatus);
    RTC_SetAlarmStatus(RTC_ALARM_CHAN_2, &G_0238eda0.alarmStatus);
}
#pragma pop

#pragma push
#pragma opt_loop_invariants off
#pragma opt_propagation off
#pragma opt_dead_assignments off
#pragma optimize_for_size on
#pragma thumb on
#pragma always_inline on
#pragma optimization_level 3

static inline BOOL Boot_HasFlag(u32 mask)
{
    return ((*(vu32 *)0x02fff890) & mask) ? 1 : 0;
}

extern void Sleep_EmptyHook(void);

static inline BOOL Pad_IsFolded(void)
{
    return ((*(vu16 *)0x02ffffa8) & 0x8000) >> 15;
}

#define SLEEP_FLAGS (*(vu32 *)&G_0238eda0.flags)
#define SLEEP_REQUESTED 0x40
#define SLEEP_LID_CLOSING 0x100
#define SLEEP_LID_WAS_CLOSED 0x200
#define REG_DISPCNT_SUB (*(vu32 *)0x04001000)

static inline void Sleep_SetFlag(int f)
{
    SLEEP_FLAGS = SLEEP_FLAGS | f;
}

static inline void Sleep_ClearFlag(u32 f)
{
    u32 flags = SLEEP_FLAGS;

    SLEEP_FLAGS = flags & ~f;
}

static inline BOOL Sleep_Test(u32 f)
{
    u32 flags = SLEEP_FLAGS;

    return (flags & f) == f ? 1 : 0;
}

/* Called every frame: goes to sleep when the lid closes, and handles a card or Game Pak being pulled out. */
void Sleep_Update(void)
{
    int folded;
    BOOL last;

    folded = Pad_IsFolded();
    last = Sleep_Test(SLEEP_LID_WAS_CLOSED);
    if ((last ^ folded) & ~folded) {
        Sleep_SetFlag(SLEEP_LID_CLOSING);
    } else {
        Sleep_ClearFlag(SLEEP_LID_CLOSING);
    }
    if (folded) {
        Sleep_SetFlag(SLEEP_LID_WAS_CLOSED);
    } else {
        Sleep_ClearFlag(SLEEP_LID_WAS_CLOSED);
    }
    if (!Sleep_Test(2) && !Sleep_Test(0x1000) && Pad_IsFolded()) {
        Sleep_SetFlag(SLEEP_REQUESTED);
        if (G_0238eda0.onSleep) {
            G_0238eda0.onSleep();
        }
        Card_WaitCheckIdle();
        OS_WaitIrq(1, 1);
        GX_DispOff();
        REG_DISPCNT_SUB &= ~0x10000;
        OS_WaitIrq(1, 1);
        if (CTRDG_IsExisting()) {
            PM_GoSleepMode((Sleep_Test(1) ? 2 : 0) | 0x14, 0, 0);
            CTRDG_IsPulledOut();
        } else {
            PM_GoSleepMode((Sleep_Test(1) ? 2 : 0) | 4, 0, 0);
        }
        OS_WaitIrq(1, 1);
        OS_WaitIrq(1, 1);
        GX_DispOn();
        REG_DISPCNT_SUB |= 0x10000;
    } else if (System_GetState()->flagBits.unk_9) {
        if (!System_GetState()->flagBits.userScreenOnly) {
            if (Pad_IsFolded()) {
                PM_SetBackLight(2, 0);
            } else if (System_GetState()->flagBits.unk_10) {
                Sleep_EmptyHook();
            }
        }
    }
    if (Sleep_Test(SLEEP_REQUESTED)) {
        Card_PollRemoved();
        Card_WaitCheckIdle();
        if (Card_PollRemoved() || (Boot_HasFlag(1) && CTRDG_IsPulledOut())) {
            PM_ForceToPowerOff();
        }
        if (G_0238eda0.onWake) {
            G_0238eda0.onWake();
        }
        Sleep_ClearFlag(SLEEP_REQUESTED);
        return;
    }
    if (Card_PollRemoved() || (Boot_HasFlag(1) && CTRDG_IsPulledOut())) {
        if (G_0238eda0.onSleep) {
            G_0238eda0.onSleep();
        }
        OSi_TerminateAfterExitHook();
        return;
    }
    if (Sleep_Test(SLEEP_LID_CLOSING) && G_0238eda0.unk_10) {
        G_0238eda0.unk_10();
    }
}
#pragma pop

#pragma push
#pragma optimize_for_size on

void Sleep_SetSleepCallback(SleepCallback callback)
{
    G_0238eda0.onSleep = callback;
}
#pragma pop

#pragma push
#pragma optimize_for_size on

void Sleep_SetWakeCallback(SleepCallback callback)
{
    G_0238eda0.onWake = callback;
}
#pragma pop
