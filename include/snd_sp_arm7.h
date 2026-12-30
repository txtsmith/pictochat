// ARM7 sound driver functions that the ARM9 library has a command-building
// function of the same name for, with other parameters.
#ifndef SND_SP_ARM7_H
#define SND_SP_ARM7_H

#include "include/nds/types.h"
#include "include/os_tick.h"
#include "include/nitro/snd/common/bank.h"

void SND_PrepareSeq(int playerNo, const void *base, u32 offset, SNDBankData *bank);
void SND_SetupCapture(int capture, int format, void *buffer, int length, BOOL loop, int in, int out);
void SND_SetupAlarm(int no, OSTick tick, OSTick period, int id);
void SND_StartAlarm(int no);
void SND_StopAlarm(int no);
u16 SND_CalcTimer(int timer, int pitch);

#endif
