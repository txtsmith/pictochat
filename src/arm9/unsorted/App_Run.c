// flags: -O4,p
#include "include/chat_scene.h"
#include "include/comm_state.h"
#include "include/string_table.h"
#include "include/system_state.h"
#include "include/repeat_timer.h"
#include "include/game_heap.h"
#include "include/melody.h"
#include "include/name_tag_cache.h"
#include "include/nitro/mi/memory.h"
#include "include/nitro/os/interrupt.h"
#include "include/nitro/ctrdg/ctrdg.h"
#include "include/nitro/spi/pm.h"
#include "include/input.h"
#include "include/text_sprite.h"

#pragma push
#pragma thumb on
#pragma optimize_for_size on

typedef volatile u16 vreg16;

#define reg_GXS_DB_DISPCNT (*(volatile u32 *)0x04001000)
#define reg_GX_VCOUNT (*(volatile u16 *)0x04000006)
#define G2S_BG0CNT (*(vreg16 *)0x04001008)
#define G2S_BG1CNT (*(vreg16 *)0x0400100a)
#define G2S_BG2CNT (*(vreg16 *)0x0400100c)
#define G2S_BG3CNT (*(vreg16 *)0x0400100e)
#define G2S_BG0OFS (*(volatile u32 *)0x04001010)

static inline void GXS_SetVisiblePlane(int plane) { reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | (plane << 8); }
static inline s32 GX_GetVCount(void) { return reg_GX_VCOUNT; }

#define SetBGControl(reg, bits) ((reg) = ((reg) & 0x43) | (bits))
#define SetBGPriority(reg, priority) ((reg) = ((reg) & ~3) | (priority))

extern void Sleep_SetSleepCallback(void (*)(void *));
extern void Sleep_SetWakeCallback(void (*)(void *));
extern void App_OnSleep(void *);
extern void App_OnWake(void *);
extern void Boot_VBlankIntr(void);
extern void Sound_StopAll(int);
extern void Sound_StopEffects(void);
extern void Sound_StartIdleWatch(void);
extern void Fade_StartFromWhite(void);
extern void Fade_StartToWhite(void);
extern void Fade_Update(void);
extern BOOL Fade_IsDone(void);
extern void DrawCanvas_SetupScreen(void);
extern void SubScreen_ResetBgOffsets(void);
extern void Oam_ClearAll(void);
extern void Oam_FinishFrame(void);
extern void Oam_TransferPending(void);
extern void SubScreenBlend_Init(void);
extern BOOL SubScreenBlend_StepForward(void);
extern BOOL SubScreenBlend_StepBack(void);
extern int ChatScreen_Update(void);
extern void ChatScreen_UploadVram(void);
extern void Sleep_Update(void);
extern void Sound_Update(void);
extern void ChatSound_Update(void);
extern void ChatComm_Init(void);
extern void Comm_ScheduleEnd(void);
extern void Power_ForceOff(void);
extern void ChatScene_TickClock(void);
extern BOOL ButtonBar_IsItemPressed(int);
extern void RoomSelect_Init(BOOL);
extern BOOL RoomSelect_StepFadeIn(void);
extern BOOL RoomSelect_StepQuit(void);
extern int RoomSelect_Update(void);
extern BOOL RoomSelect_StepFade(void);
extern BOOL RoomSelect_IsConfirmingQuit(void);
extern void RoomSelect_HandleJoinResultStub(void);
extern void App_UpdateUi(void);
void ChatLog_Init(void);

void App_Run(void)
{
    int waitFrames = 0;
    BOOL fading = TRUE;
    BOOL done;

    G_0239c914.nextScreen = 1;
    G_0239c914.screen = 0;
    G_0239c914.state = 0;
    OS_SetIrqFunction(1, Boot_VBlankIntr);
    Sleep_SetSleepCallback(App_OnSleep);
    Sleep_SetWakeCallback(App_OnWake);
    Sound_StopAll(8);
    Fade_StartFromWhite();
    Fade_Update();
    Input_Init();
    KeyRepeat_Init(0x3f3);
    Heap_Init();
    ChatSound_Init();
    G2S_BG0OFS = 0x190011;
    SetBGControl(G2S_BG0CNT, 0x4110);
    SetBGControl(G2S_BG1CNT, 0x308);
    SetBGControl(G2S_BG2CNT, 0x418);
    SetBGControl(G2S_BG3CNT, 0x504);
    SetBGPriority(G2S_BG0CNT, 3);
    SetBGPriority(G2S_BG1CNT, 0);
    SetBGPriority(G2S_BG2CNT, 1);
    SetBGPriority(G2S_BG3CNT, 2);
    ChatLog_Init();
    DrawCanvas_SetupScreen();
    SubScreen_ResetBgOffsets();
    GXS_SetVisiblePlane(1);
    ChatLog_AddMessage((u16 *)StringTable_GetString(7), 0x13);
    MI_CpuFill8(&G_0239c92c, 0, 4);
    G_0239c914.unk_c = 0;
    OS_WaitVBlankIntr();
    while (TRUE) {
        Oam_ClearAll();
        Input_Update();
        KeyRepeat_Update();
        if (G_0239c914.nextScreen != 0 && G_0239c914.state == 0) {
            G_0239c914.screen = G_0239c914.nextScreen;
            switch (G_0239c914.screen) {
            case 1:
                RoomSelect_Init(FALSE);
                ChatLog_Update();
                G_0239c914.state = 1;
                break;
            case 2:
                SubScreenBlend_Init();
                G_0239c914.state = 1;
                break;
            case 3:
                G_0239c914.state = 5;
                break;
            }
            G_0239c914.nextScreen = 0;
        } else {
            switch (G_0239c914.state) {
            case 0:
                break;
            case 1:
                switch (G_0239c914.screen) {
                case 1:
                    if (fading == TRUE) {
                        Fade_Update();
                        if (Fade_IsDone()) {
                            fading = FALSE;
                        }
                    }
                    done = RoomSelect_StepFadeIn();
                    if (done && G_0239c914.unk_c == 0 && !fading) {
                        G_0239c914.unk_c = 1;
                        waitFrames = 0;
                        Sound_StopEffects();
                        OS_WaitVBlankIntr();
                        ChatComm_Init();
                        Sound_StartIdleWatch();
                        G_0239c914.state = 6;
                    }
                    break;
                case 2:
                    done = SubScreenBlend_StepForward();
                    break;
                }
                if (done && G_0239c914.state != 6) {
                    G_0239c914.state = 2;
                }
                break;
            case 2:
                switch (G_0239c914.screen) {
                case 1:
                    G_0239c914.nextScreen = RoomSelect_Update();
                    break;
                case 2:
                    G_0239c914.nextScreen = ChatScreen_Update();
                    break;
                }
                if (G_0239c914.nextScreen != 0) {
                    if (G_0239c914.nextScreen == 3) {
                        Sleep_SetSleepCallback(NULL);
                        Sleep_SetWakeCallback(NULL);
                        Comm_ScheduleReset();
                        Comm_WaitForReady(FALSE);
                        Comm_ScheduleEnd();
                        G_0239c914.state = 4;
                        G_0239c914.clockTick = 0;
                    } else {
                        G_0239c914.state = 3;
                    }
                }
                break;
            case 3:
                Fade_Update();
                switch (G_0239c914.screen) {
                case 1:
                    if (G_0239c914.nextScreen != 3) {
                        done = RoomSelect_StepFade();
                    } else {
                        ChatScene_TickClock();
                        done = RoomSelect_StepQuit();
                    }
                    break;
                case 2:
                    done = SubScreenBlend_StepBack();
                    break;
                }
                if (done && Fade_IsDone()) {
                    G_0239c914.state = 0;
                }
                break;
            case 6:
                if (Comm_GetState() == 1) {
                    G_0239c914.state = 2;
                } else if (G_0239c914.unk_c != 0) {
                    waitFrames++;
                    if (waitFrames > 180) {
                        Comm_SetState(COMM_STATE_ENDED);
                        RoomSelect_HandleJoinResultStub();
                        G_0239c914.state = 7;
                    }
                }
                App_UpdateUi();
                break;
            case 4:
                App_UpdateUi();
                Fade_StartToWhite();
                if (Comm_GetState() == 0) {
                    RoomSelect_IsConfirmingQuit();
                    Heap_Destroy();
                    G_0239c914.state = 3;
                }
                break;
            case 5:
                ChatScene_TickClock();
                if (G_0239c914.clockTick != 0) {
                    Power_ForceOff();
                    return;
                }
                break;
            case 7:
                if (ButtonBar_IsItemPressed(0)) {
                    PM_ForceToPowerOff();
                }
                App_UpdateUi();
                break;
            }
        }
        Oam_FinishFrame();
        TextCanvas_LoadPendingSprites(TextCanvas_GetMain());
        TextCanvas_LoadPendingSprites(TextCanvas_GetSub());
        if (Comm_GetState() >= 1) {
            Sleep_Update();
        }
        Sound_Update();
        (*(int *)((u8 *)System_GetState() + 4))++;
        ChatSound_Update();
        if (G_0239c914.screen == 2 && GX_GetVCount() < 210) {
            ChatScreen_UploadVram();
            G_0239c914.vramUploaded = TRUE;
        }
        Oam_TransferPending();
        CTRDG_IsPulledOut();
    }
}
#pragma pop
