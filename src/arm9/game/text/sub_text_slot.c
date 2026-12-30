// flags: -O4,p
#include "include/name_tag_cache.h"
#include "include/nitro/mi/memory.h"
#include "include/text_sprite.h"
#include "include/oam_buffer.h"
#include "include/sprite_anim.h"
#include "include/comm_queue.h"
#include "include/font.h"
#include "include/font_access.h"
#include "include/msl_string.h"

#pragma push
#pragma thumb on
#pragma optimize_for_size on

void SubTextSlot_InitAll(void)
{
    int i;

    MIi_CpuClearFast(0, G_0239f4f8, sizeof(G_0239f4f8));
    G_0239f4f4 = 0;
    for (i = 0; i < SUB_TEXT_SLOT_COUNT; i++) {
        TextSprite_Create(TextCanvas_GetSub(), &G_0239f4f8[i].sprite, G_0233b904, 1);
    }
}
#pragma pop

#pragma push
#pragma opt_lifetimes off
#pragma opt_propagation off
#pragma thumb on
#pragma optimize_for_size on

typedef struct PeerProfile {
    u16 name[10];
    u16 message[26];
    u16 color;
} PeerProfile;

extern CommPeer *Comm_GetPeer(int index);
extern u8 *Comm_GetPeerPayload(void *packet);

#define SUB_SLOT_NAME(slot) ((u16 *)(slot).unk_0)
#define SUB_SLOT_MESSAGE(slot) ((u16 *)((slot).unk_0 + 0x16))
#define SUB_SCREEN_ROWS 0xde

// Fills the sub screen's name tags from the peers' profiles and spreads them over
// the screen's height. When they don't all fit, each name is cut short, with an
// ellipsis at its end.
void SubTextSlot_UpdateMembers(void)
{
    PeerProfile *profile;
    int width;
    long slot;
    int step;
    int height;
    u16 name[11];
    int i;
    u16 *text;
    int space;
    G_0239f4f4 = 0;
    i = 0;
    do {
        profile = (PeerProfile *)Comm_GetPeerPayload(Comm_GetPeer(i));
        if (profile != NULL) {
            wcsncpy(SUB_SLOT_NAME(G_0239f4f8[G_0239f4f4]), profile->name, 10);
            wcsncpy(SUB_SLOT_MESSAGE(G_0239f4f8[G_0239f4f4]), profile->message, 26);
            G_0239f4f8[G_0239f4f4].colorIndex = profile->color;
            G_0239f4f4++;
        }
        i++;
    } while (i < SUB_TEXT_SLOT_COUNT);
    height = 0;
    space = SUB_SCREEN_ROWS - (int)G_0239f4f4 * 14;
    for (i = 0; i < (int)G_0239f4f4; i++) {
        height += Font_GetTextWidth(Font_GetSecondFont(), SUB_SLOT_NAME(G_0239f4f8[i]), 1) + 2;
    }
    if (height <= space) {
        space -= height;
        for (slot = 0; slot < (int)G_0239f4f4; slot++) {
            TextSprite_SetMessage(&G_0239f4f8[slot].sprite, G_0233b904, (int)G_0239f4f8[slot].colorIndex % 2 ? 2 : 1);
            TextSprite_SetText(&G_0239f4f8[slot].sprite, SUB_SLOT_NAME(G_0239f4f8[slot]));
            G_0239f4f8[slot].sprite.palette = G_0239f4f8[slot].colorIndex / 2u + 8;
            G_0239f4f8[slot].y = space;
            space += G_0239f4f8[slot].sprite.width + 16;
        }
    } else {
        name[10] = 0;
        step = (SUB_SCREEN_ROWS << 12) / (int)G_0239f4f4;
        width = (step >> 12) - 16;
        for (slot = 0; slot < (int)G_0239f4f4; slot++) {
            wcsncpy(name, SUB_SLOT_NAME(G_0239f4f8[slot]), 10);
            while (name[0] != 0) {
                text = name;
                if (Font_GetTextWidth(Font_GetSecondFont(), text, 1) < width) {
                    break;
                }
                *(text + wcslen(text) - 1) = 0;
                if (wcslen(text) != 0) {
                    *(text + wcslen(text) - 1) = 0x2026;
                }
            }
            TextSprite_SetMessage(&G_0239f4f8[slot].sprite, G_0233b904, (int)G_0239f4f8[slot].colorIndex % 2 ? 2 : 1);
            TextSprite_SetText(&G_0239f4f8[slot].sprite, name);
            G_0239f4f8[slot].sprite.palette = G_0239f4f8[slot].colorIndex / 2u + 8;
            G_0239f4f8[slot].y = (step * slot + 0x800) >> 12;
        }
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on

#define FRAME_CELL_EVEN     0x18
#define FRAME_CELL_ODD      0x19
#define FRAME_CELL_MIDDLE   0x16
#define FRAME_CELL_BOTTOM   0x17
#define FRAME_PALETTE_BASE  8

void SubTextSlot_DrawAll(void)
{
    int i;
    u16 color;
    int frame;
    int width;
    int rows;
    BOOL shortTail;
    int j;

    for (i = 0; i < (int)G_0239f4f4; i++) {
        if (G_0239f4f8[i].sprite.width != 0) {
            TextSprite_Draw(&G_0239f4f8[i].sprite, G_0239f4f8[i].y - 1, 0, 0, 0);
        }
        color = G_0239f4f8[i].colorIndex;
        if ((int)color % 2) {
            frame = FRAME_CELL_ODD;
        } else {
            frame = FRAME_CELL_EVEN;
        }
        OamBuffer_AddSpriteAtWithPalette(Oam_GetSubBuffer(), G_0235ed70, &G_0233b5cc, frame,
                                         G_0239f4f8[i].y, 0, (u32)color / 2 + FRAME_PALETTE_BASE);

        width = G_0239f4f8[i].sprite.width;
        rows = ((width + 2) & ~7) / 8;
        if (((width + 7) & ~7) - rows * 8 < 4) {
            shortTail = TRUE;
        } else {
            shortTail = FALSE;
        }
        for (j = 0; j < rows + 1; j++) {
            OamBuffer_AddSpriteAtWithPalette(Oam_GetSubBuffer(), G_0235ed70, &G_0233b5cc, FRAME_CELL_MIDDLE,
                                             G_0239f4f8[i].y + j * 8, 0, 0);
        }
        OamBuffer_AddSpriteAtWithPalette(Oam_GetSubBuffer(), G_0235ed70, &G_0233b5cc, FRAME_CELL_BOTTOM,
                                         G_0239f4f8[i].y + j * 8 - shortTail * 8 / 2, 0, 0);
    }
}
#pragma pop
