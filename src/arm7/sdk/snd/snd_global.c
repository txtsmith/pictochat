// flags: -O4,s
#include "include/spi_sp_arm7.h"
#include "include/nitro/snd/snd.h"
#include "include/nitro/os/systemCall.h"
#include "include/os_wram_arm7.h"

#pragma push
#pragma thumb on

#define REG_SOUNDCNT_8 (*(volatile unsigned char *)0x04000501)

void SND_Enable(void)
{
    REG_SOUNDCNT_8 |= 0x80;
}
#pragma pop

#pragma push
#pragma thumb on

void SND_BeginSleep(void)
{
    REG_SOUNDCNT_8 &= ~0x80;
    SVC_SoundBiasReset(0x80);
    FUN_022c7394(0x40000);
    PM_SetAmp(0);
    REG_POWCNT2 &= ~1;
}
#pragma pop

#pragma push
#pragma thumb on

void SND_EndSleep(void)
{
    REG_POWCNT2 |= 1;
    PM_SetAmp(1);
    SVC_SoundBiasSet(0x100);
    FUN_022c7394(0x7ab80);
    REG_SOUNDCNT_8 |= 0x80;
}
#pragma pop

#pragma push
#pragma thumb on

#define REG_SOUNDCNT_VOL (*(volatile unsigned char *)0x04000500)

void SND_SetMasterVolume(int volume)
{
    REG_SOUNDCNT_VOL = (unsigned char)volume;
}
#pragma pop

#pragma push
#pragma thumb on

void SND_SetOutputSelector(int left, int right, int channel1, int channel3)
{
    int enable = (REG_SOUNDCNT_8 & 0x80) ? 1 : 0;
    REG_SOUNDCNT_8 = (unsigned char)((enable << 7) | (channel3 << 5) | (channel1 << 4) | (right << 2) | left);
}
#pragma pop
