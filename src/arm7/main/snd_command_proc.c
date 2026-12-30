// flags: -O4,s
#include "include/nitro/snd/snd.h"
#include "include/os_wram_arm7.h"
#include "include/os_message.h"
#include "include/nitro/snd/common/work.h"
#include "include/nitro/snd/common/command.h"
#include "include/nitro/snd/common/bank.h"
#include "include/os_tick.h"
#include "include/snd_main_arm7.h"
#include "include/snd_exchannel_arm7.h"
#include "include/snd_seq_player_arm7.h"
#include "include/snd_sp_arm7.h"

extern OSMessageQueue G_038069bc;

#pragma push
#pragma thumb on
#pragma always_inline on

extern void FUN_022ca09c(const void *src, void *dst, u32 size);
typedef struct SNDDriverInfo { SNDWork work; u32 chCtrl[16]; SNDWork *workAddress; u32 lockedChannels; } SNDDriverInfo;

#define REG_CNT_HI(ch) (*(vu8 *)(0x04000403 + (ch) * 16))
#define REG_CAP0 (*(vu8 *)0x04000508)
#define REG_CAP1 (*(vu8 *)0x04000509)
#define REG_CAPS (*(vu16 *)0x04000508)

static inline void StartChannel(int ch)
{
    REG_CNT_HI(ch) |= 0x80;
}

static inline void StartTimer(u32 chBitMask, u32 capBitMask, u32 alarmBitMask, u32 flags)
{
    int i;
    u32 mode;

    mode = FUN_022c6f28();
    for (i = 0; i < 16 && chBitMask != 0; i++, chBitMask >>= 1) {
        if (chBitMask & 1) {
            StartChannel(i);
        }
    }
    if (capBitMask & 1) {
        if (capBitMask & 2) {
            REG_CAPS |= 0x8080;
        } else {
            REG_CAP0 |= 0x80;
        }
    } else if (capBitMask & 2) {
        REG_CAP1 |= 0x80;
    }
    for (i = 0; i < 8 && alarmBitMask != 0; i++, alarmBitMask >>= 1) {
        if (alarmBitMask & 1) {
            SND_StartAlarm(i);
        }
    }
    FUN_022c6f34(mode);
    SND_UpdateSharedWork();
}

static inline void StopTimer(u32 chBitMask, u32 capBitMask, u32 alarmBitMask, int flags)
{
    int i;
    u32 mode;

    mode = FUN_022c6f28();
    for (i = 0; i < 8 && alarmBitMask != 0; i++, alarmBitMask >>= 1) {
        if (alarmBitMask & 1) {
            SND_StopAlarm(i);
        }
    }
    for (i = 0; i < 16 && chBitMask != 0; i++, chBitMask >>= 1) {
        if (chBitMask & 1) {
            SND_StopChannel(i, flags);
        }
    }
    if (capBitMask & 1) {
        REG_CAP0 = 0;
    }
    if (capBitMask & 2) {
        REG_CAP1 = 0;
    }
    FUN_022c6f34(mode);
    SND_UpdateSharedWork();
}

static inline void SetChannelTimer(u32 chBitMask, int timer)
{
    int i;

    for (i = 0; i < 16 && chBitMask != 0; i++, chBitMask >>= 1) {
        if (chBitMask & 1) {
            SND_SetChannelTimer(i, timer);
        }
    }
}

static inline void SetChannelVolume(u32 chBitMask, int volume, int shift)
{
    int i;

    for (i = 0; i < 16 && chBitMask != 0; i++, chBitMask >>= 1) {
        if (chBitMask & 1) {
            SND_SetChannelVolume(i, volume, shift);
        }
    }
}

static inline void SetChannelPan(u32 chBitMask, int pan)
{
    int i;

    for (i = 0; i < 16 && chBitMask != 0; i++, chBitMask >>= 1) {
        if (chBitMask & 1) {
            SND_SetChannelPan(i, pan);
        }
    }
}

static inline void ReadDriverInfo(SNDDriverInfo *info)
{
    int i;

    FUN_022ca09c(&SNDi_Work, info, sizeof(SNDWork));
    info->workAddress = &SNDi_Work;
    for (i = 0; i < 16; i++) {
        info->chCtrl[i] = SND_GetChannelControl(i);
    }
    info->lockedChannels = SND_GetLockedChannel(0);
}

// SND_CommandProc: runs every command list the ARM9 has queued.
void SND_CommandProc(void)
{
    OSMessage message;
    SNDCommand *p;
    SNDCommand command;

    while (FUN_022c7c98(&G_038069bc, &message, 0)) {
        p = (SNDCommand *)message;
        while (p != NULL) {
            command = *p;
            switch (command.id) {
            case 0:
                SND_StartSeq(command.arg[0], (void *)command.arg[1], command.arg[2], (SNDBankData *)command.arg[3]);
                break;
            case 1:
                SND_StopSeq(command.arg[0]);
                break;
            case 2:
                SND_PrepareSeq(command.arg[0], (void *)command.arg[1], command.arg[2], (SNDBankData *)command.arg[3]);
                break;
            case 3:
                SND_StartPreparedSeq(command.arg[0]);
                break;
            case 4:
                SND_PauseSeq(command.arg[0], command.arg[1]);
                break;
            case 5:
                SND_SkipSeq(command.arg[0], command.arg[1]);
                break;
            case 6:
                SNDi_SetPlayerParam(command.arg[0], command.arg[1], command.arg[2], command.arg[3]);
                break;
            case 7:
                SNDi_SetTrackParam(command.arg[0] & 0xffffff, command.arg[1], command.arg[2], command.arg[3], (command.arg[0] >> 24) & 0xff);
                break;
            case 8:
                SND_SetTrackMute(command.arg[0], command.arg[1], command.arg[2]);
                break;
            case 9:
                SND_SetTrackAllocatableChannel(command.arg[0], command.arg[1], command.arg[2]);
                break;
            case 10:
                SND_SetPlayerLocalVariable(command.arg[0], command.arg[1], command.arg[2]);
                break;
            case 11:
                SND_SetPlayerGlobalVariable(command.arg[0], command.arg[1]);
                break;
            case 12:
                StartTimer(command.arg[0], command.arg[1], command.arg[2], command.arg[3]);
                break;
            case 13:
                StopTimer(command.arg[0], command.arg[1], command.arg[2], command.arg[3]);
                break;
            case 17:
                SND_SetupCapture((command.arg[2] >> 31) & 1, (command.arg[2] >> 30) & 1, (void *)command.arg[0], command.arg[1], (command.arg[2] >> 29) & 1, (command.arg[2] >> 28) & 1, (command.arg[2] >> 27) & 1);
                break;
            case 18:
                SND_SetupAlarm(command.arg[0], command.arg[1], command.arg[2], command.arg[3]);
                break;
            case 19:
                SetChannelTimer(command.arg[0], command.arg[1]);
                break;
            case 20:
                SetChannelVolume(command.arg[0], command.arg[1], command.arg[2]);
                break;
            case 21:
                SetChannelPan(command.arg[0], command.arg[1]);
                break;
            case 14:
                SND_SetupChannelPcm(command.arg[0] & 0xffff, (void *)(command.arg[1] & 0x7ffffff), (command.arg[3] >> 24) & 3, (command.arg[3] >> 26) & 3, command.arg[3] & 0xffff, command.arg[2] & 0x3fffff, (command.arg[2] >> 24) & 0x7f, (command.arg[2] >> 22) & 3, (command.arg[0] >> 16) & 0xffff, (command.arg[3] >> 16) & 0x7f);
                break;
            case 15:
                SND_SetupChannelPsg(command.arg[0], command.arg[3], command.arg[1] & 0x7f, (command.arg[1] >> 8) & 3, (command.arg[2] >> 8) & 0xffff, command.arg[2] & 0x7f);
                break;
            case 16:
                SND_SetupChannelNoise(command.arg[0], command.arg[1] & 0x7f, (command.arg[1] >> 8) & 3, (command.arg[2] >> 8) & 0xffff, command.arg[2] & 0x7f);
                break;
            case 22:
                SND_SetSurroundDecay(command.arg[0]);
                break;
            case 23:
                SND_SetMasterVolume(command.arg[0]);
                break;
            case 24:
                SND_SetMasterPan(command.arg[0]);
                break;
            case 25:
                SND_SetOutputSelector(command.arg[0], command.arg[1], command.arg[2], command.arg[3]);
                break;
            case 26:
                SND_LockChannel(command.arg[0], command.arg[1]);
                break;
            case 27:
                SND_UnlockChannel(command.arg[0], command.arg[1]);
                break;
            case 28:
                SND_StopUnlockedChannel(command.arg[0], command.arg[1]);
                break;
            case 30:
                SND_InvalidateSeq((void *)command.arg[0], (void *)command.arg[1]);
                break;
            case 31:
                SND_InvalidateBank((void *)command.arg[0], (void *)command.arg[1]);
                break;
            case 32:
                SND_InvalidateWave((void *)command.arg[0], (void *)command.arg[1]);
                break;
            case 29:
                G_03805838 = (SNDSharedWork *)command.arg[0];
                break;
            case 33:
                ReadDriverInfo((SNDDriverInfo *)command.arg[0]);
                break;
            }
            p = command.next;
        }
        G_03805838->finishCommandTag++;
    }
}
#pragma pop

#pragma push
#pragma thumb on

extern BOOL FUN_022ca0e0(OSMessageQueue *queue, OSMessage msg, int flags);

void SND_PxiFifoCallback(int tag, u32 data)
{
    u32 mode = FUN_022c6f28();

    if (data >= 0x02000000) {
        FUN_022ca0e0(&G_038069bc, (OSMessage)data, 0);
    } else if (data == 0) {
        SND_SendWakeupMessage();
    }
    FUN_022c6f34(mode);
}
#pragma pop
