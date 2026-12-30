// flags: -O4,p
#include "include/nitro/spi/pm.h"
#include "include/input.h"
#include "include/sound.h"
#include "include/msl_string.h"
#include "include/comm_channel.h"
#include "include/chat_log.h"
#include "include/room_select.h"
#include "include/dialog.h"
#include "include/screen_transition.h"
#include "include/button_bar.h"
#include "include/chat_scene.h"
#include "include/nitro/gx/g2.h"
#include "include/TextLayoutEngine.h"
#include "include/comm_state.h"
#include "include/text_canvas.h"
#include "include/name_tag_cache.h"
#include "include/nitro/mi/memory.h"
#include "include/owner_info.h"
#include "include/nitro/gx/gx_load.h"
#include "include/oam_buffer.h"
#include "include/text_sprite.h"
#include "include/touch_button.h"
#include "include/sprite_anim.h"

#pragma push
#pragma thumb on
#pragma optimize_for_size on

#define ROOM_COUNT 4

/* One row of the room list (0x8c bytes). */
typedef struct {
    TextSprite name;        /* 0x00 */
    TextSprite members;     /* 0x40: "n/16" or a placeholder */
    int buttonId;           /* 0x80 */
    int frame;              /* 0x84 */
    int linkFrame;          /* 0x88: signal strength icon, 0 for none */
} RoomRow;

typedef struct { int id[ROOM_COUNT]; } RoomIds;
extern RoomRow G_0239bed8[ROOM_COUNT];
extern TextSprite G_0239be98;
extern TouchButton G_0239be8c;
extern u8 G_0239be68[], G_0239be84[];
extern const RoomIds G_0233a08c, G_0233a0bc, G_0233a09c, G_0233a0ac;
extern const u16 G_0233b498[], G_0233b4a4[];
extern u8 G_0233b9d4[];
extern u8 G_02348ce4[], G_02348ee4[], G_023490e4[], G_02349a1c[];
extern void ButtonBar_Init(int, int, int);
extern void ButtonBar_Show(void);
extern void Dialog_InitSprites(TextCanvas *);
extern void OamBuffer_Reset(OamBuffer *);
extern void OamBuffer_LoadCharacters(OamBuffer *, void *);
extern void TextCanvas_Init(TextCanvas *canvas, u32 charVramOffset);
extern void ButtonBar_InitSprites(TextCanvas *);

void RoomSelect_Init(BOOL fromChat)
{
    int i;

    G_0239be54.unk_8 = 0;
    GXS_LoadOBJPltt(G_02348ce4, 0, G_02348ee4 - G_02348ce4);
    GXS_LoadOBJPltt(&G_023490e4[USER_INFO->favoriteColor * 0x20], 0x1e0, 0x20);
    Dialog_Reset();
    if (fromChat) {
        ButtonBar_Init(0x1f, 0x22, 6);
    } else {
        ButtonBar_Init(0x1a, 0x23, 6);
    }
    ButtonBar_Show();
    OamBuffer_Reset(Oam_GetSubBuffer());
    OamBuffer_LoadCharacters(Oam_GetSubBuffer(), G_02349a1c);
    TextCanvas_Init(TextCanvas_GetSub(), Oam_GetSubBuffer()->charVramOffset);
    ButtonBar_InitSprites(TextCanvas_GetSub());
    Dialog_InitSprites(TextCanvas_GetSub());
    TextSprite_CreateFromString(TextCanvas_GetSub(), &G_0239be98, G_0233b9d4, 12);
    {
        RoomIds nameIds = G_0233a08c;
        RoomIds memberIds = G_0233a0bc;
        RoomIds buttonIds = G_0233a09c;
        RoomIds frames = G_0233a0ac;

        MI_CpuFill8(G_0239bed8, 0, sizeof(G_0239bed8));
        for (i = 0; i < ROOM_COUNT; i++) {
            TextSprite_CreateFromString(TextCanvas_GetSub(), &G_0239bed8[i].name, G_0233b9d4, nameIds.id[i]);
            TextSprite_Create(TextCanvas_GetSub(), &G_0239bed8[i].members, G_0233b9d4, memberIds.id[i]);
            TextSprite_SetText(&G_0239bed8[i].members, G_0233b498);
            G_0239bed8[i].buttonId = buttonIds.id[i];
            G_0239bed8[i].frame = frames.id[i];
            G_0239bed8[i].linkFrame = 0;
        }
    }
    MI_CpuFill8(G_0239be68, 0, 0x30);
    MI_CpuFill8(G_0239be84, 0, 8);
    G_0239be54.selectedRoom = *App_GetRoom();
    G_0239be54.unk_34 = G_0239be54.unk_30 = G_0239be54.selectedRoom << 17;
    TouchButton_Reset(&G_0239be8c);
    G_0239be54.state = ROOM_SELECT_STATE_0;
    G_0239be54.unk_10 = 0;
}
#pragma pop

void RoomSelect_OnWake(void)
{
    G_0239be54.state = 5;
    Dialog_RequestClose();
}

#pragma push
#pragma thumb on
#pragma optimize_for_size on
#pragma always_inline on

#define ROOM_SLIDE_STEPS 16

extern void Sound_RestartEffects(void);

#define reg_GX_DISPCNT (*(volatile u32 *)0x04000000)
#define reg_GXS_DB_DISPCNT (*(volatile u32 *)0x04001000)
#define G2_BLDCNT ((u32 *)0x04000050)
#define G2S_BLDCNT ((u32 *)0x04001050)

static inline void GX_SetVisiblePlane(int plane) { reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | (plane << 8); }
static inline void GXS_SetVisiblePlane(int plane) { reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | (plane << 8); }

#define FadeInBlend(reg, plane1, plane2, step, steps) \
    do { \
        fadeOut = Math_RemainingRatioFx4(step, steps); \
        fadeIn = Math_RatioFx4(step, steps); \
        G2x_SetBlendAlpha_(reg, plane1, plane2, fadeIn, fadeOut); \
    } while (0)

BOOL RoomSelect_StepFadeIn(void)
{
    int y;
    int step;
    int fadeIn;
    int fadeOut;

    if (G_0239be54.fadeStep < ROOM_SLIDE_STEPS) {
        G_0239be54.fadeStep++;
    }
    y = (G_0239be54.fadeStep + 6) * 3 / 2 - 24;
    if (y > 0) {
        y = 0;
    }
    G_0239be54.unk_18 = y;
    if (G_0239be54.slideStep < ROOM_SLIDE_STEPS) {
        G_0239be54.slideStep++;
        if (G_0239be54.slideStep < 8) {
            GX_SetVisiblePlane(0xf);
            GXS_SetVisiblePlane(9);
            FadeInBlend(G2_BLDCNT, 0xe, 1, G_0239be54.slideStep, 8);
            FadeInBlend(G2S_BLDCNT, 8, 1, G_0239be54.slideStep, 8);
        } else {
            step = G_0239be54.slideStep - 8;
            GX_SetVisiblePlane(0x1f);
            GXS_SetVisiblePlane(0x19);
            FadeInBlend(G2_BLDCNT, 0x10, 0xe, step, 8);
            FadeInBlend(G2S_BLDCNT, 0x10, 8, step, 8);
        }
        if (G_0239be54.slideStep == ROOM_SLIDE_STEPS) {
            Sound_RestartEffects();
        }
    } else {
        GX_SetVisiblePlane(0x1f);
        GXS_SetVisiblePlane(0x18);
        FadeInBlend(G2S_BLDCNT, 0x10, 0xf, G_0239be54.fadeStep, ROOM_SLIDE_STEPS);
    }
    ButtonBar_Update();
    Dialog_Update();
    RoomSelect_Draw();
    if (G_0239be54.slideStep == ROOM_SLIDE_STEPS && G_0239be54.fadeStep == ROOM_SLIDE_STEPS) {
        return TRUE;
    }
    return FALSE;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on
#pragma always_inline on

#define FadeOutBlend(reg, plane1, plane2, step, steps) \
    do { \
        fadeIn = Math_RatioFx4(step, steps); \
        fadeOut = Math_RemainingRatioFx4(step, steps); \
        G2x_SetBlendAlpha_(reg, plane1, plane2, fadeOut, fadeIn); \
    } while (0)

extern void ButtonBar_Hide(void);
extern void ButtonBar_SetItemString(int stringId, int index);
extern void ButtonBar_EnableItem0(void);
extern void ButtonBar_EnableItem1(void);
extern BOOL ButtonBar_IsItemPressed(int index);
extern const HitBoxTable G_0233b554;
extern CommHost *Comm_FindHost(int channel);
extern BOOL Comm_EnterRoom(int room, CommHost *host);
extern int Comm_GetHostLinkLevel(void *host);
extern int Comm_LinkLevelToBars(int level);
extern u8 Comm_GetBeaconMemberCount(const u8 *beacon);
extern u16 *String_FormatNumber(u16 *dest, int value);
extern void RoomSelect_HandleJoinResult(void);
extern void Comm_Start(void);

#define reg_G2S_DB_BG1CNT (*(volatile u16 *)0x0400100a)
#define reg_G2S_DB_BG1OFS (*(volatile u32 *)0x04001012)

BOOL RoomSelect_StepQuit(void)
{
    int step;
    int fadeIn;
    int fadeOut;

    if (G_0239be54.slideStep < ROOM_SLIDE_STEPS) {
        G_0239be54.slideStep++;
        G_0239be54.unk_10 += 4;
        GXS_SetVisiblePlane(0x18);
        FadeOutBlend(G2S_BLDCNT, 0, 8, G_0239be54.slideStep, 16);
        if (G_0239be54.slideStep == ROOM_SLIDE_STEPS) {
            G_0239be54.fadeStep = 0;
            reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & 0x43) | 0x4110;
            reg_G2S_DB_BG1OFS = 0x190011;
            reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & ~3) | 3;
            ButtonBar_Hide();
        }
    } else {
        G_0239be54.fadeStep++;
        if (G_0239be54.fadeStep < 16) {
            G_0239be54.unk_18 = -(G_0239be54.fadeStep * 2);
            GX_SetVisiblePlane(0xd);
            FadeOutBlend(G2_BLDCNT, 4, 8, G_0239be54.fadeStep, 16);
        } else {
            step = G_0239be54.fadeStep - 16;
            GX_SetVisiblePlane(9);
            GXS_SetVisiblePlane(0xa);
            FadeOutBlend(G2_BLDCNT, 8, 1, step, 16);
            FadeOutBlend(G2S_BLDCNT, 8, 2, step, 16);
        }
    }
    ButtonBar_Update();
    Dialog_Update();
    RoomSelect_Draw();
    if (G_0239be54.fadeStep == 32) {
        return TRUE;
    }
    return FALSE;
}

#pragma pop

#pragma push
#pragma optimize_for_size on

#define FADE_STEPS 16
#define BLEND_PLANE_OBJ 0x10
#define BLEND_PLANE_BGS 0x0F

BOOL RoomSelect_StepFade(void)
{
    int fadeIn;
    int fadeOut;

    if (G_0239be54.fadeStep < FADE_STEPS)
        G_0239be54.fadeStep++;

    fadeIn = Math_RatioFx4(G_0239be54.fadeStep, FADE_STEPS);
    fadeOut = Math_RemainingRatioFx4(G_0239be54.fadeStep, FADE_STEPS);
    G2x_SetBlendAlpha_((u32 *)&reg_G2S_DB_BLDCNT, BLEND_PLANE_OBJ, BLEND_PLANE_BGS, fadeOut, fadeIn);
    ButtonBar_Update();
    Dialog_Update();
    RoomSelect_Draw();
    return G_0239be54.fadeStep == FADE_STEPS;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on
#pragma always_inline on

static inline void ScanNextRoom(void)
{
    u16 text[8];
    CommHost *host;
    int i;

    G_0239be54.unk_24 = 0;
    Comm_OpenRoom(G_0239be54.scanRoom, 0, 0, 1000);
    G_0239be54.scanRoom = (G_0239be54.scanRoom + 1) % ROOM_COUNT;
    for (i = 0; i < ROOM_COUNT; i++) {
        host = Comm_FindHost(i);
        if (host != NULL) {
            G_0239bed8[i].linkFrame = Comm_LinkLevelToBars(Comm_GetHostLinkLevel(host)) + 8;
            String_FormatNumber(text, Comm_GetBeaconMemberCount((u8 *)host));
            wcscat(text, G_0233b4a4);
            TextSprite_SetText(&G_0239bed8[i].members, text);
        } else {
            G_0239bed8[i].linkFrame = 0;
            wcscpy(text, G_0233b498);
            TextSprite_SetText(&G_0239bed8[i].members, text);
        }
    }
}
static inline void SetupBar(void)
{
    ButtonBar_SetItemString(0x1a, 0);
    ButtonBar_SetItemString(0x23, 1);
    ButtonBar_EnableItem0();
    ButtonBar_EnableItem1();
}
static inline void HandleMenu(void)
{
    int keys = Input_GetPressedOrRepeated();
    u16 held = Input_GetHeld(0x300);
    int i;

    if (keys & 0x40) {
        if (G_0239be54.selectedRoom > 0) {
            G_0239be54.selectedRoom--;
            G_0239be54.unk_30 = G_0239be54.selectedRoom << 17;
            Sound_PlaySeq(0x1d);
        }
    } else if (keys & 0x80) {
        if (G_0239be54.selectedRoom < ROOM_COUNT - 1) {
            G_0239be54.selectedRoom++;
            G_0239be54.unk_30 = G_0239be54.selectedRoom << 17;
            Sound_PlaySeq(0x1d);
        }
    } else if (held != 0) {
        if (G_0239be54.shoulderScroll == 0) {
            if ((held & 0x200) && !(held & 0x100)) {
                G_0239be54.shoulderScroll = 1;
            } else if ((held & 0x100) && !(held & 0x200)) {
                G_0239be54.shoulderScroll = 2;
            }
        } else if (G_0239be54.shoulderScroll == 1 || G_0239be54.shoulderScroll == 3) {
            if (held & 0x100) {
                G_0239be54.shoulderScroll = 3;
                G_0239be54.scrollDelay = (G_0239be54.scrollDelay + 1) % 10;
                if (G_0239be54.scrollDelay == 0) {
                    ChatLog_ScrollDown();
                }
            }
            if (!(held & 0x200)) {
                G_0239be54.shoulderScroll = 0;
            }
        } else if (G_0239be54.shoulderScroll == 2 || G_0239be54.shoulderScroll == 4) {
            if (held & 0x200) {
                G_0239be54.shoulderScroll = 4;
                G_0239be54.scrollDelay = (G_0239be54.scrollDelay + 1) % 10;
                if (G_0239be54.scrollDelay == 0) {
                    ChatLog_ScrollUp();
                }
            }
            if (!(held & 0x100)) {
                G_0239be54.shoulderScroll = 0;
            }
        }
        if ((unsigned int)G_0239be54.shoulderScroll <= 2) {
            if (keys & 0x200) {
                ChatLog_CursorDown();
            } else if (keys & 0x100) {
                ChatLog_CursorUp();
            }
        }
    } else if (held == 0) {
        G_0239be54.shoulderScroll = 0;
        G_0239be54.scrollDelay = 0;
    }
    for (i = 0; i < ROOM_COUNT; i++) {
        if (TouchButton_WasTapped(&G_0239be8c, G_0239bed8[i].buttonId)) {
            G_0239be54.joinRequested = TRUE;
            G_0239be54.selectedRoom = i;
        }
    }
    if (ButtonBar_IsItemPressed(0)) {
        G_0239be54.joinRequested = TRUE;
    } else if (ButtonBar_IsItemPressed(1)) {
        Sound_PlaySeq(0x1a);
        G_0239be54.state = 1;
        Dialog_ShowString(0x41, 1);
        ButtonBar_SetItemString(0x1f, 0);
        ButtonBar_SetItemString(0x20, 1);
    }
}
static inline BOOL HandleState(void)
{
    switch (G_0239be54.state) {
    case 0:
        HandleMenu();
        break;
    case 1:
        if (ButtonBar_IsItemPressed(0)) {
            Sound_PlaySeq(0x1c);
            return TRUE;
        }
        if (ButtonBar_IsItemPressed(1)) {
            Sound_PlaySeq(0x20);
            G_0239be54.state = 0;
            Dialog_RequestClose();
            SetupBar();
        }
        break;
    case 2:
    case 4:
        if (ButtonBar_IsItemPressed(0)) {
            Sound_PlaySeq(0x1a);
            G_0239be54.state = 0;
            Dialog_RequestClose();
            SetupBar();
            Comm_LeaveRoom();
        }
        break;
    case 3:
        if (ButtonBar_IsItemPressed(0)) {
            PM_ForceToPowerOff();
        }
        break;
    case 5:
        if (!Dialog_IsOpen()) {
            Dialog_ShowString(0x3f, 1);
            ButtonBar_SetItemString(0x1f, 0);
            ButtonBar_SetItemString(0x22, 1);
        }
        if (ButtonBar_IsItemPressed(0)) {
            Comm_Start();
            G_0239be54.state = 0;
            Dialog_RequestClose();
            Sound_PlaySeq(0x1a);
            SetupBar();
        } else if (ButtonBar_IsItemPressed(1)) {
            G_0239be54.state = 6;
            Dialog_RequestClose();
            Sound_PlaySeq(0x20);
        }
        break;
    case 6:
        if (!Dialog_IsOpen()) {
            Dialog_ShowString(0x41, 1);
            ButtonBar_SetItemString(0x1f, 0);
            ButtonBar_SetItemString(0x20, 1);
        }
        if (ButtonBar_IsItemPressed(0)) {
            G_0239be54.state = 7;
            Dialog_RequestClose();
            Sound_PlaySeq(0x1c);
        } else if (ButtonBar_IsItemPressed(1)) {
            G_0239be54.state = 5;
            Dialog_RequestClose();
            Sound_PlaySeq(0x20);
        }
        break;
    case 7:
        if (!Dialog_IsOpen()) {
            Comm_Start();
            return TRUE;
        }
        break;
    }
    return FALSE;
}

int RoomSelect_Update(void)
{
    RoomSelect_HandleJoinResult();
    if (Comm_GetState() == 1) {
        ScanNextRoom();
    }
    if (HandleState()) {
        G_0239be54.fadeStep = 0;
        G_0239be54.slideStep = 0;
        Dialog_RequestClose();
        ButtonBar_Update();
        Dialog_Update();
        RoomSelect_Draw();
        return 3;
    }
    ButtonBar_Update();
    Dialog_Update();
    RoomSelect_Draw();
    if (G_0239be54.state == 0) {
        TouchButton_Update(&G_0239be8c, &G_0233b554);
    }
    G_0239be54.unk_34 = (G_0239be54.unk_34 * 8 + (s32)G_0239be54.unk_30 * 2) / 10;
    if (G_0239be54.joinRequested) {
        if (Comm_GetState() >= 1) {
            Sound_PlaySeq(0x1b);
            *App_GetRoom() = G_0239be54.selectedRoom;
            CommChannels_EndScan();
            Comm_EnterRoom(G_0239be54.selectedRoom, NULL);
            G_0239be54.fadeStep = 0;
            return 2;
        }
    }
    return 0;
}
#pragma pop

#pragma push
#pragma optimize_for_size on

BOOL RoomSelect_IsConfirmingQuit(void)
{
    return G_0239be54.state == ROOM_SELECT_STATE_1;
}
#pragma pop

void RoomSelect_HandleJoinResultStub(void)
{
    RoomSelect_HandleJoinResult();
}

void App_UpdateUi(void) {
    ButtonBar_Update();
    Dialog_Update();
    RoomSelect_Draw();
}

#pragma push
#pragma optimize_for_size on

#define ROOM_RESULT_FULL 12
#define ROOM_RESULT_REJECTED 13
#define ROOM_RESULT_FAILED 14

extern void ButtonBar_SetItemString(int stringId, int index);
extern void ButtonBar_DisableItem1(void);

void RoomSelect_HandleJoinResult(void)
{
    u16 text[128];

    if (G_0239be54.state == ROOM_SELECT_STATE_FULL)
        return;
    if (G_0239be54.state == ROOM_SELECT_STATE_REJECTED)
        return;
    if (G_0239be54.state == ROOM_SELECT_STATE_FAILED)
        return;

    switch (Comm_GetState()) {
    case ROOM_RESULT_FULL:
        G_0239be54.state = ROOM_SELECT_STATE_FULL;
        Dialog_ShowString(0x33, DIALOG_TYPE_WAIT);
        ButtonBar_SetItemString(0x1b, 0);
        ButtonBar_DisableItem1();
        break;
    case ROOM_RESULT_REJECTED:
        G_0239be54.state = ROOM_SELECT_STATE_REJECTED;
        TextLayout_SetSpacing(text, *App_GetRoom());
        Dialog_ShowText(0x34, 1, text);
        ButtonBar_SetItemString(0x1b, 0);
        ButtonBar_DisableItem1();
        break;
    case ROOM_RESULT_FAILED:
        G_0239be54.state = ROOM_SELECT_STATE_FAILED;
        Dialog_ShowString(0x35, DIALOG_TYPE_WAIT);
        ButtonBar_SetItemString(0x1b, 0);
        ButtonBar_DisableItem1();
        break;
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on
#pragma always_inline on

/* One row of the room list (0x8c bytes). */

extern SpriteAnim G_0233b79c;
extern void ButtonBar_Draw(void);
extern void Dialog_Draw(void);
extern void OamBuffer_AddSpriteAtWithObjMode(OamBuffer *buf, void *sprite, SpriteAnim *anim, int frameNo, int x, int y, int objMode);
extern void OamBuffer_AddSpriteAtWithPaletteAndObjMode(OamBuffer *buf, void *sprite, SpriteAnim *anim, int frameNo, int x, int y, int palette, int objMode);

static inline int RowPalette(int i)
{
    switch (TouchButton_GetState(&G_0239be8c, G_0239bed8[i].buttonId)) {
    case -1:
        return 2;
    case 1:
        return 3;
    case 2:
        return 4;
    default:
        return 2;
    }
}

void RoomSelect_Draw(void)
{
    int i;
    int palette;
    RoomRow *rows;
    int linkFrame;

    ChatLog_LoadVisibleRows();
    TextSprite_Draw(&G_0239be98, 0, G_0239be54.unk_18, 0, 0);
    ButtonBar_Draw();
    Dialog_Draw();
    OamBuffer_AddSpriteAtWithObjMode(Oam_GetSubBuffer(), G_02349a1c, &G_0233b79c, 12, 0, G_0239be54.unk_10 + ((G_0239be54.unk_34 + 0x800) >> 12), 1);
    for (i = 0; i < ROOM_COUNT; i++) {
        rows = G_0239bed8;
        palette = RowPalette(i);
        TextSprite_Draw(&G_0239bed8[i].name, 0, G_0239be54.unk_10, 0, 1);
        linkFrame = G_0239bed8[i].linkFrame;
        if (linkFrame != 0) {
            OamBuffer_AddSpriteAtWithObjMode(Oam_GetSubBuffer(), G_02349a1c, &G_0233b79c, linkFrame, 0, G_0239be54.unk_10 + i * 32, 1);
        }
        TextSprite_Draw(&G_0239bed8[i].members, 0, G_0239be54.unk_10, 0, 1);
        OamBuffer_AddSpriteAtWithPaletteAndObjMode(Oam_GetSubBuffer(), G_02349a1c, &G_0233b79c, rows[i].frame, 0, G_0239be54.unk_10, palette, 1);
        OamBuffer_AddSpriteAtWithPaletteAndObjMode(Oam_GetSubBuffer(), G_02349a1c, &G_0233b79c, 0, 0, G_0239be54.unk_10 + i * 32, palette, 1);
    }
    ChatLog_Update();
}
#pragma pop
