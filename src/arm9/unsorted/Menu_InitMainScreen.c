// flags: -O4,p
#include "include/chat_scene.h"
#include "include/owner_info.h"
#include "include/oam_buffer.h"
#include "include/text_canvas.h"
#include "include/name_tag_cache.h"
#include "include/nitro/gx/g2.h"
#include "include/nitro/gx/gx_load.h"
#include "include/nitro/mi/memory.h"
#include "include/nitro/os/cache.h"

#pragma push
#pragma opt_common_subs off
#pragma opt_propagation off
#pragma opt_rotateloops off
#pragma thumb on
#pragma optimize_for_size on
#pragma always_inline on

typedef volatile u16 vreg16;

#define reg_GX_DISPCNT (*(volatile u32 *)0x04000000)
#define G2_BG0CNT (*(vreg16 *)0x04000008)
#define G2_BG1CNT (*(vreg16 *)0x0400000a)
#define G2_BG2CNT (*(vreg16 *)0x0400000c)
#define G2_BG3CNT (*(vreg16 *)0x0400000e)
#define G2_BG0OFS (*(volatile u32 *)0x04000010)
#define G2_BG1OFS (*(volatile u32 *)0x04000014)
#define G2_BG2OFS (*(volatile u32 *)0x04000018)
#define G2_BG3OFS (*(volatile u32 *)0x0400001c)

static inline void GX_SetVisiblePlane(int plane) { reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | (plane << 8); }
// The parts are joined one at a time, the compiler would fold them otherwise.
#define DEFINE_BG_CONTROL(name, reg)                                                    \
    static inline void name(int size, int color, int screenBase, int charBase)          \
    {                                                                                   \
        u32 value = (reg) & 0x43;                                                       \
        value |= size << 14;                                                            \
        value |= color << 7;                                                            \
        value |= screenBase << 8;                                                       \
        value |= charBase << 2;                                                         \
        (reg) = value;                                                                  \
    }
DEFINE_BG_CONTROL(G2_SetBG0Control, G2_BG0CNT)
DEFINE_BG_CONTROL(G2_SetBG1Control, G2_BG1CNT)
DEFINE_BG_CONTROL(G2_SetBG2Control, G2_BG2CNT)
DEFINE_BG_CONTROL(G2_SetBG3Control, G2_BG3CNT)

#define SetBGPriority(reg, priority) ((reg) = ((reg) & ~3) | (priority))

typedef struct RoomBg {
    u16 backdrop;
    int unk_4;
    int unk_8;
    int fade;
    int unk_10;
} RoomBg;

extern RoomBg G_0236b590;
extern u16 backdrop_0236b590;       // G_0236b590.backdrop, which has its own pool entry
extern struct { int unk_0; int unk_4; int unk_8; } G_0236b5b0;
extern u8 G_023490e4[], G_02342984[], G_02343b64[], G_023484e4[];
extern u8 G_02345ce4[], G_023464e4[], G_02344ce4[], G_023454e4[], G_02349a1c[];
extern OamBuffer *Oam_GetMainBuffer(void);
extern void OamBuffer_Reset(OamBuffer *);
extern void OamBuffer_LoadCharacters(OamBuffer *, void *);
extern void TextCanvas_Init(TextCanvas *canvas, u32 charVramOffset);
extern void NicknameLabel_Create(int kind);

#define USER_COLOR_PLTT(color) (G_023490e4 + (color) * 0x20)

void Menu_InitMainScreen(int kind)
{
    u32 color;
    int y;
    int x;
    u16 *map;

    G_0236b590.unk_4 = 1;
    color = USER_INFO->favoriteColor;
    SetBGPriority(G2_BG0CNT, 0);
    SetBGPriority(G2_BG1CNT, 0);
    SetBGPriority(G2_BG2CNT, 3);
    SetBGPriority(G2_BG3CNT, 3);
    G2_BG0OFS = 0;
    G2_BG1OFS = 0;
    G2_BG2OFS = 0;
    G2_BG3OFS = 0;
    GX_LoadOBJPltt(USER_COLOR_PLTT(color), 0x1e0, 0x20);
    if (kind != 2) {
        G_0236b590.unk_8 = 0;
        if (kind == 3) {
            G_0236b590.fade = 12;
            G_0236b590.unk_10 = 1;
            G2x_SetBlendAlpha_((u32 *)0x04000050, 4, 8, 0, 16);
        } else {
            G_0236b590.fade = 31;
            G2x_SetBlendBrightness_((u16 *)0x04000050, 0x1f, 16);
        }
        G2_SetBG0Control(0, 0, 0, 4);
        G2_SetBG1Control(0, 0, 13, 2);
        G2_SetBG2Control(0, 0, 14, 4);
        G2_SetBG3Control(0, 0, 15, 4);
        map = G2_GetBG1ScrPtr();
        for (y = 0; y < 24; y++) {
            for (x = 0; x < 32; x++) {
                *(u16 *)(x * 2 + (u32)((u8 *)map + y * 64)) = (x + y * 32) | 0x3000;
            }
        }
        MIi_CpuClear32(0, G2_GetBG1CharPtr(), 0x8000);
        GX_LoadBG2Char(G_02342984, 0, G_02343b64 - G_02342984);
        GX_LoadBGPltt(G_023484e4, 0, G_023486e4 - G_023484e4);
        G_0236b590.backdrop = 0;
        DC_StoreRange(&backdrop_0236b590, 2);
        GX_LoadBGPltt(&backdrop_0236b590, 0, 2);
        GX_LoadBGPltt(USER_COLOR_PLTT(color), 0x1e0, 0x20);
        GX_LoadBG2Scr(G_02345ce4, 0, G_023464e4 - G_02345ce4);
        GX_LoadBG3Scr(G_02344ce4, 0, G_023454e4 - G_02344ce4);
        GX_SetVisiblePlane(G_0236b590.fade);
    }
    OamBuffer_Reset(Oam_GetMainBuffer());
    OamBuffer_LoadCharacters(Oam_GetMainBuffer(), G_02349a1c);
    TextCanvas_Init(TextCanvas_GetMain(), Oam_GetMainBuffer()->charVramOffset);
    NicknameLabel_Create(kind);
    G_0236b5b0.unk_8 = 0;
}
#pragma pop
