// flags: -O4,p
#include "include/game_common.h"
#include "include/touch_button.h"
#include "include/text_sprite.h"
#include "include/name_tag_cache.h"
#include "include/oam_buffer.h"
#include "include/dialog.h"
#include "include/clock.h"
#include "include/input.h"
#include "include/owner_info.h"
#include "include/string_table.h"
#include "include/nitro/gx/g2.h"
#include "include/nitro/gx/gx.h"
#include "include/nitro/gx/gx_vramcnt.h"
#include "include/sprite_data.h"
#include "include/nitro/gx/gx_load.h"
#include "include/nitro/mi/memory.h"
#include "include/nitro/os/interrupt.h"
#include "include/rtc.h"
#include "include/text_canvas.h"

#pragma push
#pragma thumb on
#pragma optimize_for_size on
#pragma always_inline on

typedef volatile u16 vreg16;

#define reg_GX_DISPCNT (*(vu32 *)0x04000000)
#define reg_GXS_DISPCNT (*(vu32 *)0x04001000)
#define G2_BG1CNT (*(vreg16 *)0x0400000a)
#define G2S_BG0CNT (*(vreg16 *)0x04001008)
#define G2S_BG1CNT (*(vreg16 *)0x0400100a)
#define G2S_BG2CNT (*(vreg16 *)0x0400100c)
#define G2S_BG3CNT (*(vreg16 *)0x0400100e)
#define G2S_BG0OFS (*(vu32 *)0x04001010)
#define G2S_BG1OFS (*(vu32 *)0x04001014)
#define G2S_BG2OFS (*(vu32 *)0x04001018)
#define G2S_BG3OFS (*(vu32 *)0x0400101c)
#define SetBGControl(reg, bits) ((reg) = ((reg) & 0x43) | (bits))
#define SetBGPriority(reg, priority) ((reg) = ((reg) & ~3) | (priority))
#define SetBGMosaicOff(reg) ((reg) &= ~0x40)

static inline void GX_SetVisiblePlane(int plane) { reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | (plane << 8); }
static inline void GXS_SetVisiblePlane(int plane) { reg_GXS_DISPCNT = (reg_GXS_DISPCNT & ~0x1f00) | (plane << 8); }

typedef struct MenuItemArea { s32 unk_0; s32 unk_4; s32 stringId; s32 unk_c; } MenuItemArea;
typedef struct MenuItem { MenuItemArea area; TextSprite sprite; } MenuItem;      /* 0x50 */

typedef struct Banner {
    u8 icon[0x200];
    u16 palette[16];
    u16 titles[6][0x80];                /* by language */
} Banner;

typedef struct StartMenu {
    MenuItem items[5];                  /* 0x000 */
    int state;                          /* 0x190 */
    int itemCount;                      /* 0x194 */
    TouchButton button;                 /* 0x198 */
    int selected;                       /* 0x1a4 */
    u8 unk_1a8[0xb00 - 0x1a8];
    int unk_b00;
    int unk_b04;
    u8 unk_b08[0x2c];                   /* the banner header is the end of it */
    Banner banner;                      /* 0xb34 */
    u8 unk_1354[0x1354 - 0xb34 - sizeof(Banner)];
    int language;                       /* 0x1354 */
    int unk_1358;
    int unk_135c;
    int unk_1360;
    u32 unk_1364_0 : 2;
    u32 unk_1364_2 : 1;
    u32 unk_1364_3 : 1;
    u32 hasBanner : 1;
    u32 unk_1364_5 : 5;
    u32 isBirthday : 1;
    u32 unk_1364_11 : 21;
} StartMenu;

extern StartMenu G_0236a228;
extern const MenuItemArea G_02339f94[5];
extern const u16 G_02339f28[1], G_02339f2a[1];
extern const s16 G_02339f38[6], G_02339f44[6], G_02339f50[6];
extern u8 G_0233b82c[];
extern u8 screenEnd_023454e4[];         /* of G_02344ce4; the next table starts there */
extern u8 G_02342984[], G_02343b64[], G_023484e4[], G_023486e4[], G_023454e4[], G_02345ce4[], G_023492e4[], G_023494e4[], G_02346ce4[], G_02344ce4[], G_02349a1c[], G_0235be80[];
extern void BgScreenBuffer_ResetSubBg3(void);
extern void ButtonBar_Init(int stringId0, int stringId1, u32 flags);
extern void Dialog_InitSprites(TextCanvas *canvas);
extern void ButtonBar_InitSprites(TextCanvas *canvas);
extern void Logo_LoadSprites(void);
extern void Sound_RestartEffects(void);
extern void Screen_LoadObjPaletteAndSetup(int mode);
extern OamBuffer *Oam_GetMainBuffer(void);
extern void OamBuffer_Reset(OamBuffer *);
extern void OamBuffer_LoadCharacters(OamBuffer *, void *);
extern void TextCanvas_Init(TextCanvas *canvas, u32 charVramOffset);

static inline BOOL IsToday(const RTCDate *date) { return date->month == OWNER_BIRTHDAY->month && date->day == OWNER_BIRTHDAY->day; }
static inline BOOL BootFlag(u32 mask) { return (*(vu32 *)0x02fff890 & mask) ? TRUE : FALSE; }

//PRAG
void Menu_Init(int mode)
{
    TextCanvas *canvas;
    const s16 *order;
    Banner *banner;
    RTCDate date;
    u16 text[0x81];
    u32 size;
    int lang;
    int i;

    Input_Init();
    Input_Update();
    MIi_CpuClearFast(0, &G_0236a228, sizeof(G_0236a228));
    TouchButton_Reset(&G_0236a228.button);
    G_0236a228.selected = -1;
    for (i = 0; i < 5; i++) {
        G_0236a228.items[i].area = G_02339f94[i];
    }
    G_0236a228.itemCount = 5;
    G_0236a228.unk_b00 = -1;
    G_0236a228.unk_1358 = 0x1f;
    G_0236a228.unk_135c = 0x1f;
    G_0236a228.language = USER_INFO_FLAGS->language;
    StringTable_SetLanguage(G_0236a228.language);
    Clock_GetDate(&date);
    G_0236a228.isBirthday = IsToday(&date);
    if (mode != 2) {
        MIi_CpuClearFast(0xc0, (void *)0x07000400, 0x400);
    }
    if (mode < 2) {
        GX_DispOff();
        reg_GXS_DISPCNT &= ~0x10000;
        MIi_CpuClearFast(0, (void *)0x05000400, 0x400);
        GX_SetBankForBG(1);
        GX_SetBankForOBJ(2);
        GX_SetGraphicsMode(1, 0, 0);
        SetBGControl(G2_BG1CNT, 8);
        SetBGPriority(G2_BG1CNT, 0);
        *(vu32 *)0x04000012 = 0;
        GX_SetVisiblePlane(0x10);
        size = G_02343b64 - G_02342984;
        GX_LoadBG1Char(G_02342984, 0, size);
        GX_LoadBGPltt(G_023484e4, 0, G_023486e4 - G_023484e4);
        GX_LoadBG1Scr(G_023454e4, 0, G_02345ce4 - G_023454e4);
        GX_LoadOBJPltt(G_023492e4, 0, G_023494e4 - G_023492e4);
        GX_LoadBGPltt(G_02339f28, 0, 2);
        GX_SetBankForSubBG(4);
        GX_SetBankForSubOBJ(8);
        GXS_SetGraphicsMode(0);
        SetBGControl(G2S_BG0CNT, 0x1018);
        SetBGMosaicOff(G2S_BG0CNT);
        SetBGControl(G2S_BG1CNT, 0x4110);
        SetBGMosaicOff(G2S_BG1CNT);
        SetBGMosaicOff(G2S_BG3CNT);
        reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
        reg_GXS_DISPCNT = (reg_GXS_DISPCNT & 0xffcfffef) | 0x200010;
        GXS_LoadBG1Char(G_02342984, 0, size);
        for (i = 0; i < 32; i++) {
            GXS_LoadBG1Scr(G_02346ce4 + i * 0x80, i * 0x40, 0x40);
            GXS_LoadBG1Scr(G_02346ce4 + (i * 2 + 1) * 0x40, i * 0x40 + 0x800, 0x40);
        }
        BgScreenBuffer_ResetSubBg3();
        OamBuffer_Reset(Oam_GetSubBuffer());
        OamBuffer_LoadCharacters(Oam_GetSubBuffer(), G_02349a1c);
        OamBuffer_LoadCharacters(Oam_GetMainBuffer(), G_0235be80);
    }
    SetBGPriority(G2S_BG0CNT, 0);
    SetBGPriority(G2S_BG1CNT, 3);
    SetBGPriority(G2S_BG2CNT, 0);
    SetBGPriority(G2S_BG3CNT, 0);
    G2S_BG0OFS = 0;
    G2S_BG1OFS = 0x190011;
    G2S_BG2OFS = 0;
    G2S_BG3OFS = 0;
    BgScreenBuffer_ResetSubBg3();
    MIi_CpuCopy32(G_02344ce4, (void *)0x06200000, screenEnd_023454e4 - G_02344ce4);
    ButtonBar_Init(0x1f, 0x22, 6);
    Dialog_Reset();
    canvas = TextCanvas_GetSub();
    TextCanvas_Init(canvas, CharData_GetSize((CharData *)G_02349a1c));
    ButtonBar_InitSprites(canvas);
    Dialog_InitSprites(canvas);
    for (i = 0; i < 5; i++) {
        if (G_0236a228.items[i].area.stringId >= 0) {
            TextSprite_CreateFromString(canvas, &G_0236a228.items[i].sprite, G_0233b82c, G_0236a228.items[i].area.stringId);
        }
    }
    G_0236a228.hasBanner = BootFlag(2);
    if (G_0236a228.hasBanner) {
        Mem_ZeroBytes(text, sizeof(text));
        GXS_LoadOBJ(G_0236a228.banner.icon, 0x1fe00, 0x200);
        banner = &G_0236a228.banner;
        lang = G_0236a228.language;
        if (banner->titles[lang][0] == 0) {
            if (lang == 0) {
                order = G_02339f38;
            } else if (lang == 1) {
                order = G_02339f44;
            } else {
                order = G_02339f50;
            }
            for (i = 0; i < 6; i++) {
                if (banner->titles[order[i]][0] != 0) {
                    lang = order[i];
                    break;
                }
            }
        }
        for (i = 0; i < 0x80; i++) {
            text[i] = G_0236a228.banner.titles[lang][i];
        }
        text[i] = 0;
        TextSprite_SetText(&G_0236a228.items[4].sprite, text);
        if (mode < 2) {
            Logo_LoadSprites();
        }
    } else {
        TextSprite_SetString(&G_0236a228.items[4].sprite, G_0233b82c, 0x25);
        G_0236a228.items[4].sprite.palette = 4;
    }
    Sound_RestartEffects();
    GXS_LoadBGPltt(G_02339f2a, 0, 2);
    GXS_SetVisiblePlane(0x12);
    G2x_SetBlendAlpha_((u32 *)0x04001050, 2, 0x20, 0, 16);
    Screen_LoadObjPaletteAndSetup(0);
    G_0236a228.unk_1364_3 = 1;
    G_0236a228.unk_1364_2 = 1;
    G_0236a228.unk_b04 = 0;
    G_0236a228.state = 3;
    OS_EnableIrqMask(1);
    GX_VBlankIntr(TRUE);
    GX_DispOn();
    reg_GXS_DISPCNT |= 0x10000;
}
#pragma pop
