// flags: -O4,p
#include "include/system_state.h"
#include "include/game_common.h"
#include "include/input.h"

#pragma push
#pragma thumb on
#pragma optimize_for_size on

void System_InitState(void)
{
    G_0238e1dc.flags = 0;
    G_0238e1dc.frameCount = 0;
    G_0238e1dc.flags |= 0x200;
    G_0238e1dc.flags |= 0x400;
}
#pragma pop

#pragma push
#pragma dont_inline on
#pragma optimize_for_size on

SystemState *System_GetState(void)
{
    return &G_0238e1dc;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on
#pragma always_inline on

#define HW_BOOT_FLAGS       (*(vu32 *)0x02fff890)

static inline BOOL Boot_HasFlag(u32 mask)
{
    return (HW_BOOT_FLAGS & mask) ? TRUE : FALSE;
}

typedef struct SysFlags {
    u32 needSetup : 1; u32 languageSet : 1; u32 settingsLost : 1; u32 noHoldBCheck : 1; u32 userScreenOnly : 1; u32 autoBoot : 1;
    u32 noBootButtonCheck : 1; u32 unk_7 : 1; u32 exitComboEnabled : 1; u32 bit9 : 1; u32 bit10 : 1; u32 rest : 21;
} SysFlags;

typedef struct BootByte { u8 unk_0 : 2; u8 debugger : 1; u8 rest : 5; } BootByte;

#define ST ((SysFlags *)&state->flags)

typedef struct UserFlags {
    u16 language : 3; u16 gbaScreen : 1; u16 backlight : 2; u16 autoBoot : 1; u16 unk_7 : 2; u16 settingsLost : 1; u16 birthdaySet : 1;
    u16 bit11 : 1; u16 bit12 : 1; u16 languageSet : 1; u16 bit14 : 1; u16 nicknameSet : 1;
} UserFlags;

#define UF ((UserFlags *)0x02fffce4)

static inline BOOL IsSetupComplete(void)
{
    return UF->languageSet & UF->nicknameSet & UF->bit11 & UF->bit14 & UF->birthdaySet;
}

static inline BOOL IsDebugger(void)
{
    return Boot_HasFlag(2) && ((BootByte *)0x02fffe1f)->debugger;
}

void System_InitBootFlags(void)
{
    SystemState *state = System_GetState();
    u16 keys = Input_ReadPad();

    ST->settingsLost = UF->settingsLost;
    ST->needSetup = !IsSetupComplete();
    ST->languageSet = UF->languageSet;
    ST->exitComboEnabled = ST->needSetup | ST->settingsLost;
    ST->noHoldBCheck = (keys & 8) ? 1 : 0;
    ST->noBootButtonCheck = (Boot_HasFlag(2) && ST->exitComboEnabled) && (keys & 0xd03) == 0xd03;
    ST->noBootButtonCheck |= Boot_HasFlag(2) && IsDebugger();
    ST->autoBoot = (UF->autoBoot && Boot_HasFlag(2)) && !ST->noHoldBCheck;
}
#pragma pop

#pragma push
#pragma optimize_for_size on

#define REG_KEYINPUT (*(vu16 *)0x04000130)
#define HW_BUTTON_XY_BUF (*(vu16 *)0x02FFFFA8)
#define PAD_ALL_MASK 0x2FFF
#define PAD_KEY_RIGHT 0x0010
#define PAD_KEY_LEFT 0x0020
#define PAD_KEY_UP 0x0040
#define PAD_KEY_DOWN 0x0080

/* Pad read that drops right while left is held and down while up is held. */
u16 Input_ReadPad(void)
{
    u16 keys = (u16)(((REG_KEYINPUT | HW_BUTTON_XY_BUF) ^ PAD_ALL_MASK) & PAD_ALL_MASK);

    return (u16)(keys & ~((keys & PAD_KEY_UP) << 1) & ~((keys & PAD_KEY_LEFT) >> 1));
}
#pragma pop
