// flags: -O4,p
#include "include/chat_scene.h"
#include "include/nitro/gx/gx.h"
#include "include/comm_state.h"
#include "include/chat_log.h"
#include "include/game_heap.h"
#include "include/sprite_anim.h"
#include "include/oam_buffer.h"
#include "include/text_canvas.h"
#include "include/name_tag_cache.h"
#include "include/nitro/gx/g2.h"
#include "include/nitro/gx/gx_load.h"
#include "include/nitro/mi/memory.h"
#include "include/nitro/os/cache.h"

void App_ClearVramUploaded(void)
{
    G_0239c914.vramUploaded = FALSE;
}

BOOL App_IsVramUploaded(void)
{
    return G_0239c914.vramUploaded;
}

u32 *App_GetRoom(void)
{
    return &G_0239c92c;
}

BOOL App_IsScreenActive(void)
{
    if (G_0239c914.state == 2) {
        return TRUE;
    }
    return FALSE;
}

#define REG_DISPCNT    (*(vu32 *)0x04000000)
#define REG_DB_DISPCNT (*(vu32 *)0x04001000)

extern BOOL ButtonBar_ItemHasString(int stringId, int index);
extern void RoomSelect_Init(BOOL fromChat);
extern void Comm_StopAndWait(void);

void App_OnSleep(void *arg)
{
    GX_DispOff();
    REG_DB_DISPCNT &= ~0x10000;
    REG_DISPCNT = (REG_DISPCNT & ~0x1f00) | (0 << 8);
    REG_DB_DISPCNT = (REG_DB_DISPCNT & ~0x1f00) | (0 << 8);
    RoomSelect_Init(ButtonBar_ItemHasString(0x1f, 0));
    ChatLog_HideStatus();
    G_0239c914.nextScreen = 0;
    G_0239c914.screen = 1;
    G_0239c914.state = 1;
    Comm_ResetPeers(FALSE);
    if (Comm_GetState() != COMM_STATE_ENDED) {
        Comm_StopAndWait();
    }
}

extern void RoomSelect_OnWake(void);

void App_OnWake(void *arg)
{
    RoomSelect_OnWake();
}

#pragma push
#pragma opt_dead_assignments off
#pragma thumb on
#pragma optimize_for_size on
#pragma always_inline on

typedef volatile u16 vreg16;

#define reg_GX_DISPCNT (*(volatile u32 *)0x04000000)
#define G2_BG0CNT (*(vreg16 *)0x04000008)
#define G2_BG1CNT (*(vreg16 *)0x0400000a)
#define G2_BG2CNT (*(vreg16 *)0x0400000c)
#define G2_BG3CNT (*(vreg16 *)0x0400000e)
#define G2_BG3OFS (*(volatile u32 *)0x0400001c)

static inline void GX_SetVisiblePlane(int plane) { reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | (plane << 8); }

#define SetBGControl(reg, bits) ((reg) = ((reg) & 0x43) | (bits))
#define SetBGPriority(reg, priority) ((reg) = ((reg) & ~3) | (priority))

extern OamBuffer *Oam_GetMainBuffer(void);
extern void NameTagCache_Init(void);
extern void OamBuffer_Reset(OamBuffer *);
extern void OamBuffer_LoadCharacters(OamBuffer *, void *);
extern void TextCanvas_Init(TextCanvas *canvas, u32 charVramOffset);
extern u8 G_023489e4[], G_023486e4[], G_02343b64[], G_02343d44[], G_02342984[], G_02344ce4[], G_023454e4[];
extern u16 G_0233b4ac[];

#define LOG_IMAGES_SIZE 0x100000
#define LOG_SCREEN_SIZE 0x1000
#define LOG_CHARS_SIZE 0x10080
#define LOG_ENTRIES_SIZE 0x7000
#define TILE_WORDS (32 / sizeof(u32))

void ChatLog_Init(void)
{
    u16 *map2;
    u32 pixels;
    int x3;
    int j;
    int y2;
    u32 *src;
    u32 *dst;
    u16 *map;
    u32 add;
    int x1;
    u32 used;
    int i2;
    int x2;
    int i;
    int y3;
    int y1;
    if (G_0239c930.images == NULL) {
        G_0239c930.images = Heap_Alloc(LOG_IMAGES_SIZE);
    }
    if (G_0239c930.unk_0 == NULL) {
        G_0239c930.unk_0 = Heap_Alloc(LOG_SCREEN_SIZE);
    }
    if (G_0239c930.unk_10 == NULL) {
        G_0239c930.unk_10 = Heap_Alloc(LOG_CHARS_SIZE);
    }
    if (G_0239c930.entries == NULL) {
        G_0239c930.entries = Heap_Alloc(LOG_ENTRIES_SIZE);
    }
    GX_SetVisiblePlane(1);
    SetBGControl(G2_BG0CNT, 0xf10);
    SetBGControl(G2_BG1CNT, 0x208);
    SetBGControl(G2_BG2CNT, 0x8404);
    SetBGControl(G2_BG3CNT, 0x4604);
    SetBGPriority(G2_BG0CNT, 3);
    SetBGPriority(G2_BG1CNT, 1);
    SetBGPriority(G2_BG2CNT, 2);
    SetBGPriority(G2_BG3CNT, 2);
    MIi_CpuClearFast(0, (void *)0x06400000, 0x20000);
    G2_BG3OFS = 5;
    GX_LoadOBJPltt(G_023488e4, 0, 0xc0);
    for (i = 0; i < 16; i++) {
        GX_LoadOBJPltt(G_023489e4 + i * 16, i * 32 + 16, 16);
    }
    GX_LoadBGPltt(G_023486e4, 0, (u32)(G_023486e4 + 0x200) - (u32)G_023486e4);
    GX_LoadBGPltt(G_0233b4ac, 0, 2);
    GX_LoadBG2Char(G_02343b64, 0, G_02343d44 - G_02343b64);
    {
        src = G2_GetBG2CharPtr();
        dst = src + 0x100;

        for (i2 = 0; i2 < 32; i2++) {
            // Moves the colors of the tile to the upper half of the palette, 0 stays.
            for (j = 0; j < TILE_WORDS; j++) {
                add = 0;
                pixels = src[j];
                used = pixels & 0x77777777;
                if (used & 0xf0000000) add |= 0x80000000;
                if (used & 0x0f000000) add |= 0x08000000;
                if (used & 0x00f00000) add |= 0x00800000;
                if (used & 0x000f0000) add |= 0x00080000;
                if (used & 0x0000f000) add |= 0x00008000;
                if (used & 0x00000f00) add |= 0x00000800;
                if (used & 0x000000f0) add |= 0x00000080;
                if (used & 0x0000000f) add |= 0x00000008;
                dst[j] = add + pixels;
            }
            src += 8;
            dst += 8;
        }
    }
    {
        map = G2_GetBG3ScrPtr();
        for (y1 = 0; y1 < 24; y1++) {
            for (x1 = 0; x1 < 3; x1++) {
                map[y1 * 32 + x1] = 0x7001;
            }
            for (x1 = 3; x1 < 32; x1++) {
                map[y1 * 32 + x1] = 0x7009;
            }
        }
    }
    {
        map2 = (u16 *)G2_GetBG3ScrPtr() + 0x400;
        for (y2 = 0; y2 < 24; y2++) {
            map2[y2 * 32] = 0x7009;
        }
    }
    MIi_CpuClearFast(0, G_0239c930.images, LOG_IMAGES_SIZE);
    MIi_CpuClearFast(0, G_0239c930.unk_0, 0x40);
    for (y3 = 0; y3 < 32; y3++) {
        for (x3 = 0; x3 < 32; x3++) {
            ((u16 (*)[32])G_0239c930.unk_0)[y3][x3] = x3 + y3 * 32;
        }
    }
    DC_FlushRange(G_0239c930.unk_0, LOG_SCREEN_SIZE);
    GX_LoadBG1Scr(G_0239c930.unk_0, 0, LOG_SCREEN_SIZE);
    GX_LoadBG0Char(G_02342984, 0, (u32)(G_02342984 + 0x11e0) - (u32)G_02342984);
    GX_LoadBG0Scr(G_02344ce4, 0, G_023454e4 - G_02344ce4);
    MIi_CpuClearFast(0, G_0239c930.unk_10, LOG_CHARS_SIZE);
    MIi_CpuClearFast(0, G_0239c930.entries, LOG_ENTRIES_SIZE);
    G_0239c930.head = 0;
    G_0239c930.count = 0;
    G_0239c930.scroll = 0;
    G_0239c930.cursor = 0;
    G_0239c930.unk_1c = 0;
    OamBuffer_Reset(Oam_GetMainBuffer());
    OamBuffer_LoadCharacters(Oam_GetMainBuffer(), G_0235ed70);
    TextCanvas_Init(TextCanvas_GetMain(), Oam_GetMainBuffer()->charVramOffset);
    NameTagCache_Init();
    G_0239c930.unk_24 = G_0239c930.unk_28 = 20;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on

void ChatLog_ShowStatus(void)
{
    G_0239c930.unk_28 = 0;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on

void ChatLog_HideStatus(void)
{
    G_0239c930.unk_28 = 20;
}
#pragma pop
