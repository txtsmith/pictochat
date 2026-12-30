// flags: -O4,s
#include "include/os_alarm.h"
#include "include/os_tick.h"
#include "include/os_wram_arm7.h"
#include "include/nitro/pxi/fifo.h"
#include "include/snd_sp_arm7.h"

extern void FUN_0380168d(void *arg);        // SND_AlarmHandler

#pragma push
#pragma thumb on

typedef struct SndAlarm { u8 flag; u8 id; u8 pad[2]; OSTick tick; OSTick period; OSAlarm alarm; } SndAlarm;
extern SndAlarm G_038067bc[8];
extern void FUN_022c9b24(OSAlarm *alarm);

void SND_SetupAlarm(int no, OSTick tick, OSTick period, int id)
{
    SndAlarm *a = &G_038067bc[no];

    if (a->flag) {
        FUN_022c9b24(&a->alarm);
        a->flag = FALSE;
    }
    a->tick = tick;
    a->period = period;
    a->id = id;
}
#pragma pop

#pragma push
#pragma thumb on

extern void FUN_022c9bc4(OSAlarm *alarm, OSTick tick, OSAlarmHandler handler, void *arg);

void SND_StartAlarm(int no)
{
    SndAlarm *a = &G_038067bc[no];
    OSTick tick;
    OSTick period;
    void *arg;

    if (a->flag) {
        FUN_022c9b24(&a->alarm);
        a->flag = FALSE;
    }
    tick = a->tick;
    period = a->period;
    arg = (void *)(no | a->id << 8);
    FUN_022c728c(&a->alarm);
    if (period == 0) {
        FUN_022c9bc4(&a->alarm, tick, (OSAlarmHandler)FUN_0380168d, arg);
    } else {
        FUN_022c72a4(&a->alarm, FUN_022c7298() + tick, period, (OSAlarmHandler)FUN_0380168d, arg);
    }
    a->flag = TRUE;
}
#pragma pop

#pragma push
#pragma thumb on

void SND_StopAlarm(int no)
{
    SndAlarm *a = &G_038067bc[no];

    if (a->flag) {
        FUN_022c9b24(&a->alarm);
        a->id++;
        a->flag = FALSE;
    }
}
#pragma pop

void SND_AlarmHandler(int a0)
{
    while (PXI_SendWordByFifo(7, a0, 0) < 0) {
    }
}
