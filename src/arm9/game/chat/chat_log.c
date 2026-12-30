// flags: -O4,p
#include "include/chat_log.h"
#include "include/draw_canvas.h"
#include "include/sprite_anim.h"
#include "include/nitro/gx/g2.h"
#include "include/nitro/gx/gx_load.h"
#include "include/nitro/mi/memory.h"
#include "include/nitro/os/cache.h"
#include "include/oam_buffer.h"
#include "include/text_sprite.h"
#include "include/chat_scene.h"
#include "include/msl_string.h"

#pragma push
#pragma thumb on
#pragma optimize_for_size on

/* Unwraps a ring index so entries after the head sort after the older ones. */
int ChatLog_UnwrapIndex(int index)
{
    int oldest = 0;

    if (G_0239c930.count == CHAT_LOG_FULL) {
        oldest = G_0239c930.head;
    }
    if (index < oldest) {
        index += CHAT_LOG_SLOTS;
    }
    return index;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on

int ChatLog_WrapIndex(int index)
{
    while (index < 0 || index >= CHAT_LOG_SLOTS) {
        if (index >= CHAT_LOG_SLOTS) {
            index -= CHAT_LOG_SLOTS;
        } else if (index < 0) {
            index += CHAT_LOG_SLOTS;
        }
    }
    return index;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on

int ChatLog_NextIndex(int index)
{
    index++;
    if (index >= CHAT_LOG_SLOTS) {
        index -= CHAT_LOG_SLOTS;
    }
    return index;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on

int ChatLog_PrevIndex(int index)
{
    index--;
    if (index < 0) {
        index += CHAT_LOG_SLOTS;
    }
    return index;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on

/* Converts a ring index to its position counted from the start of the log. */
int ChatLog_IndexToPosition(int index)
{
    int age = G_0239c930.head - index;

    if (age < 0) {
        age += CHAT_LOG_SLOTS;
    }
    return G_0239c930.count - age;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on

#define MAP_ROW_BYTES 0x40

extern const u8 G_02347ce4[], G_02347d24[], G_02347d64[];

/* Adds a drawing of `size` bytes to the log: its pixels, its map rows and one entry per row.
   When the log is nearly full, the oldest drawing is cleared to make room. */
void ChatLog_AddDrawing(u8 *image, int size, int kind, u16 *nickname)
{
    ChatLogEntry none;
    int bands;
    int j;
    BOOL atEnd;
    ChatLogEntry old;
    u16 tile;
    int index;
    int row;
    int tileOffset;
    ChatLogEntry entry;
    int limit;
    u8 *first;
    int i;
    int k;
    ChatLogEntry last;
    int mapRow;
    int end;
    int cursor;
    ChatLogEntry empty;
    int n;
    int entryRow;
    int lastRow;
    int palette;

    bands = (u32)size >> 11;
    if (image == NULL) {
        return;
    }
    index = G_0239c930.head;
    MIi_CpuClearFast(0, G_0239c930.images + index * CHAT_LOG_SLOT_BYTES, CHAT_LOG_SLOT_BYTES);
    row = ChatLog_NextIndex(index);
    for (i = 0; i < bands * 2; i++) {
        MIi_CpuCopyFast(image + i * CHAT_LOG_SLOT_BYTES, G_0239c930.images + row * CHAT_LOG_SLOT_BYTES, CHAT_LOG_SLOT_BYTES);
        row = ChatLog_NextIndex(row);
    }
    index = G_0239c930.head;
    MIi_CpuCopyFast(G_02347ce4, G_0239c930.unk_10 + index * MAP_ROW_BYTES, MAP_ROW_BYTES);
    index = ChatLog_NextIndex(index);
    limit = (bands - 1) * 2 + 1;
    for (k = 0; k < limit; k++) {
        MIi_CpuCopyFast(G_02347d24, G_0239c930.unk_10 + index * MAP_ROW_BYTES, MAP_ROW_BYTES);
        index = ChatLog_NextIndex(index);
    }
    MIi_CpuCopyFast(G_02347d64, G_0239c930.unk_10 + index * MAP_ROW_BYTES, MAP_ROW_BYTES);
    ChatLog_NextIndex(index);

    if (kind < 0x10) {
        palette = kind / 2 + 8;
        tileOffset = kind % 2 * 0x20;
    } else {
        switch (kind) {
        case 0x10:
            tileOffset = 0;
            palette = 3;
            break;
        case 0x11:
            tileOffset = 0;
            palette = 3;
            break;
        case 0x12:
            tileOffset = 0;
            palette = 4;
            break;
        case 0x13:
            tileOffset = 0x20;
            palette = 4;
            break;
        }
    }
    mapRow = G_0239c930.head;
    for (i = 0; i < bands * 2 + 1; i++) {
        for (j = 0; j < 32; j++) {
            tile = ((u16 (*)[32])G_0239c930.unk_10)[mapRow][j];
            ((u16 (*)[32])G_0239c930.unk_10)[mapRow][j] = ((tile & 0x3ff) + tileOffset) | (tile & 0x400) | (tile & 0x800) | (palette << 12);
        }
        mapRow = ChatLog_NextIndex(mapRow);
    }
    first = G_0239c930.images + ChatLog_NextIndex(G_0239c930.head) * CHAT_LOG_SLOT_BYTES;
    entryRow = G_0239c930.head;
    for (i = 0; i < bands * 2 + 1; i++) {
        if (nickname != NULL && i == 1) {
            MIi_CpuCopy16(nickname, G_0239c930.entries[entryRow].name, 20);
        } else {
            G_0239c930.entries[entryRow].name[0] = 0;
        }
        if (kind < ENTRY_KIND_NONE) {
            G_0239c930.entries[entryRow].kind = kind;
        } else {
            G_0239c930.entries[entryRow].kind = ENTRY_KIND_NONE;
        }
        G_0239c930.entries[entryRow].image = first;
        G_0239c930.entries[entryRow].bands = bands;
        entryRow = ChatLog_NextIndex(entryRow);
    }
    atEnd = FALSE;
    if (G_0239c930.head == G_0239c930.cursor) {
        atEnd = TRUE;
    }
    G_0239c930.head = ChatLog_WrapIndex(G_0239c930.head + bands * 2 + 1);
    if (atEnd == TRUE) {
        G_0239c930.cursor = G_0239c930.head;
        G_0239c930.unk_1c = G_0239c930.head;
    }
    G_0239c930.count += bands * 2 + 1;
    if (G_0239c930.count > CHAT_LOG_FULL) {
        G_0239c930.count = CHAT_LOG_FULL;
    }
    if (G_0239c930.count + bands * 2 + 1 > CHAT_LOG_FULL) {
        memset(&empty, 0, sizeof(empty));
        index = G_0239c930.head;
        end = ChatLog_WrapIndex(index + 0x80);
        for (; index != end; index = ChatLog_NextIndex(index)) {
            if (G_0239c930.entries[index].image != NULL) {
                MIi_CpuClearFast(0, G_0239c930.images + index * CHAT_LOG_SLOT_BYTES, CHAT_LOG_SLOT_BYTES);
                MIi_CpuClearFast(0, G_0239c930.unk_10 + index * MAP_ROW_BYTES, MAP_ROW_BYTES);
                G_0239c930.entries[index] = empty;
            }
        }
        lastRow = end;
        n = 0;
        entry = G_0239c930.entries[end];
        if (entry.image != NULL) {
            while (entry.image == G_0239c930.entries[lastRow].image) {
                n++;
                lastRow = ChatLog_NextIndex(lastRow);
            }
        }
        if (n != G_0239c930.entries[end].bands * 2 + 1) {
            memset(&none, 0, sizeof(none));
            old = G_0239c930.entries[end];
            while (old.image == G_0239c930.entries[end].image) {
                MIi_CpuClearFast(0, G_0239c930.images + end * CHAT_LOG_SLOT_BYTES, CHAT_LOG_SLOT_BYTES);
                MIi_CpuClearFast(0, G_0239c930.unk_10 + end * MAP_ROW_BYTES, MAP_ROW_BYTES);
                G_0239c930.entries[end] = none;
                end = ChatLog_NextIndex(end);
            }
        }
        if (G_0239c930.entries[ChatLog_PrevIndex(G_0239c930.cursor)].image == NULL && G_0239c930.count + bands * 2 + 1 > CHAT_LOG_FULL) {
            cursor = G_0239c930.cursor;
            while (G_0239c930.entries[cursor].image == NULL) {
                cursor = ChatLog_NextIndex(cursor);
                G_0239c930.cursor = cursor;
            }
            last = G_0239c930.entries[cursor];
            cursor = G_0239c930.cursor;
            while (last.image == G_0239c930.entries[cursor].image) {
                cursor = ChatLog_NextIndex(cursor);
                G_0239c930.cursor = cursor;
            }
        }
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on

BOOL ChatLog_OverlayScrolledImage(u8 *dest)
{
    int index;
    ChatLogEntry entry;
    int i;
    int slot;
    int count;

    index = G_0239c930.scroll >> 3;
    if ((G_0239c930.scroll & 3) == 0) {
        index = ChatLog_PrevIndex(index);
    }
    entry = G_0239c930.entries[index];
    if (entry.image != NULL && entry.kind != ENTRY_KIND_NONE) {
        slot = (u32)(entry.image - G_0239c930.images) >> 10;
        count = entry.bands * 2;
        for (i = 0; i < count; i++) {
            DrawCanvas_OverlayPixels(dest + i * CHAT_LOG_SLOT_BYTES,
                                     G_0239c930.images + slot * CHAT_LOG_SLOT_BYTES, CHAT_LOG_SLOT_BYTES);
            slot = ChatLog_NextIndex(slot);
        }
        return TRUE;
    }
    return FALSE;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on

OamBuffer *Oam_GetMainBuffer(void);

extern SpriteAnim G_0233b6e4;

void ChatLog_DrawRowSprite(int row, int index, int unused, BOOL useEntryPalette)
{
    ChatLogEntry *entry = &G_0239c930.entries[index];
    int frame;
    int palette;

    if (row == -2 || row == 0x23) {
        frame = 5;
        palette = 0;
    } else if (row == -1 || row == 0x22) {
        frame = 3;
        palette = 0;
    } else if (useEntryPalette) {
        frame = 0;
        palette = entry->kind;
    } else {
        frame = 1;
        palette = 0;
    }
    OamBuffer_AddSpriteAtWithPaletteAndPriority(Oam_GetMainBuffer(), G_0235ed70, &G_0233b6e4, frame, 0, -(row * 4), palette, 1);
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on

typedef struct { int v[4]; } FrameTable;
extern const FrameTable G_0233a0cc, G_0233a0dc;
extern int Comm_LinkLevelToBars(int level);
extern int Comm_GetLinkLevel(void);
extern void OamBuffer_AddSpriteWithPriority(OamBuffer *buf, void *sprite, SpriteAnim *anim, int frameNo, int priority);
extern void OamBuffer_AddSpriteAtWithPriority(OamBuffer *buf, void *sprite, SpriteAnim *anim, int frameNo, int x, int y, int priority);
extern OamBuffer *Oam_GetMainBuffer(void);
extern void NameTagCache_ClearSeen(void);
extern TextSprite *NameTagCache_Get(const u16 *name);
extern void NameTagCache_Purge(void);

#define LOG_ROWS_ABOVE 0x22

static inline BOOL GetDrawnRange(int *oldest, int *newest, ChatLogEntry *entry)
{
    int row;
    int index;

    if (G_0239c930.count > 0) {
        index = ChatLog_PrevIndex(G_0239c930.unk_1c);
        for (row = 0; row < LOG_ROWS_ABOVE; row++) {
            *entry = G_0239c930.entries[index];
            while (entry->image == G_0239c930.entries[index].image) {
                index = ChatLog_PrevIndex(index);
            }
            if (G_0239c930.entries[index].image == NULL || G_0239c930.head == ChatLog_NextIndex(index)) {
                break;
            }
        }
        *oldest = ChatLog_NextIndex(index);
        *newest = ChatLog_PrevIndex(G_0239c930.unk_1c);
        return TRUE;
    }
    *oldest = 0;
    *newest = 0;
    return FALSE;
}

//PRAG
void ChatLog_Update(void)
{
    FrameTable frames;
    FrameTable levels;
    ChatLogEntry entry;
    int cells[3];
    ChatLogEntry drawn;
    ChatLogEntry below;
    ChatLogEntry above;
    int rows;
    BOOL visible;
    int tagIndex;
    int fine;
    int top;
    int y;
    int last;
    int x;
    int index;
    int row;
    int left;
    int count;
    int upper;
    int i;
    int bottom;
    int oldest;
    int newest;

    if (G_0239c930.scroll != G_0239c930.cursor * 8) {
        int oldest;
        int target;
        int position;
        int step;

        if (G_0239c930.count == CHAT_LOG_FULL) {
            oldest = G_0239c930.head;
            ChatLog_UnwrapIndex(ChatLog_PrevIndex(oldest));
        } else {
            oldest = 0;
        }
        target = ChatLog_UnwrapIndex(G_0239c930.cursor);
        if (target == oldest) {
            target += CHAT_LOG_SLOTS;
        }
        position = ChatLog_UnwrapIndex(G_0239c930.scroll >> 3) * 8 + (G_0239c930.scroll & 7);
        if (position >> 3 <= oldest && G_0239c930.count == CHAT_LOG_FULL) {
            position += CHAT_LOG_SLOTS * 8;
        }
        if (target * 8 > position) {
            step = (target * 8 - position) >> 3;
            if (step < 6) {
                step = 6;
            }
            position += step;
            if (target * 8 < position) {
                position = target * 8;
            }
        } else if (target * 8 < position) {
            step = (position - target * 8) >> 3;
            if (step < 6) {
                step = 6;
            }
            position -= step;
            if (target * 8 > position) {
                position = target * 8;
            }
        }
        while (position >= CHAT_LOG_SLOTS * 8) {
            position -= CHAT_LOG_SLOTS * 8;
        }
        G_0239c930.scroll = position;
    }
    OamBuffer_AddSpriteWithPriority(Oam_GetMainBuffer(), G_0235ed70, &G_0233b6e4, 0x14, 1);
    OamBuffer_AddSpriteWithPriority(Oam_GetMainBuffer(), G_0235ed70, &G_0233b6e4, 0x15, 1);
    {
        frames = G_0233a0cc;

        OamBuffer_AddSpriteAtWithPriority(Oam_GetMainBuffer(), G_0235ed70, &G_0233b6e4, frames.v[*App_GetRoom()], 0, G_0239c930.unk_24, 1);
    }
    {
        levels = G_0233a0dc;

        OamBuffer_AddSpriteAtWithPriority(Oam_GetMainBuffer(), G_0235ed70, &G_0233b6e4, levels.v[Comm_LinkLevelToBars(Comm_GetLinkLevel())], 0, -G_0239c930.unk_24, 1);
    }
    if (G_0239c930.unk_24 < G_0239c930.unk_28) {
        G_0239c930.unk_24++;
    } else if (G_0239c930.unk_24 > G_0239c930.unk_28) {
        G_0239c930.unk_24--;
    }
    i = 0;
    if (G_0239c930.count > 0) {
        index = ChatLog_PrevIndex(G_0239c930.unk_1c);
        for (; i < LOG_ROWS_ABOVE; i++) {
            entry = G_0239c930.entries[index];

            rows = entry.bands * 2 + 1;
            row = G_0239c930.scroll >> 3;
            if (G_0239c930.scroll & 3) {
                left = 25;
            } else {
                row = ChatLog_PrevIndex(row);
                left = 24;
            }
            last = index;
            for (; rows > 0; rows--) {
                last = ChatLog_PrevIndex(last);
            }
            last = ChatLog_NextIndex(last);
            for (; left > 0; left--) {
                if (row == last || row == index) {
                    visible = TRUE;
                    goto draw;
                }
                row = ChatLog_PrevIndex(row);
                if (row == G_0239c930.head) {
                    break;
                }
            }
            visible = FALSE;
draw:
            ChatLog_DrawRowSprite(i, index, 0, visible);
            while (entry.image == G_0239c930.entries[index].image) {
                index = ChatLog_PrevIndex(index);
            }
            if (G_0239c930.entries[index].image == NULL || G_0239c930.head == ChatLog_NextIndex(index)) {
                break;
            }
        }
        if (i == LOG_ROWS_ABOVE) {
            for (i = 0; i < 2; i++) {
                above = G_0239c930.entries[index];

                ChatLog_DrawRowSprite(i + LOG_ROWS_ABOVE, index, 0, FALSE);
                while (above.image == G_0239c930.entries[index].image) {
                    index = ChatLog_PrevIndex(index);
                }
                if (G_0239c930.entries[index].image == NULL || G_0239c930.head == ChatLog_NextIndex(index)) {
                    break;
                }
            }
        }
        upper = G_0239c930.unk_1c;
        if (upper != G_0239c930.head) {
            for (i = 0; i < 2; i++) {
                below = G_0239c930.entries[upper];

                if (below.image == NULL) {
                    break;
                }
                ChatLog_DrawRowSprite(-1 - i, upper, 0, FALSE);
                while (below.image == G_0239c930.entries[upper].image) {
                    upper = ChatLog_NextIndex(upper);
                }
                if (upper == G_0239c930.head) {
                    break;
                }
            }
        }
    }
    fine = G_0239c930.scroll & 7;
    tagIndex = G_0239c930.scroll >> 3;
    ChatLog_IndexToPosition(tagIndex);
    NameTagCache_ClearSeen();
    for (i = 0; i < 25; i++) {
        if (G_0239c930.entries[tagIndex].name[0] != 0) {
            TextSprite *tag = NameTagCache_Get(G_0239c930.entries[tagIndex].name);
            int k;

            tag->palette = G_0239c930.entries[tagIndex].kind;
            if (tag->palette == ENTRY_KIND_NONE) {
                tag->palette = 0;
            }
            y = (23 - i) * 8 - fine;
            TextSprite_Draw(tag, 0, y, 1, 0);
            if (G_0239c930.entries[tagIndex].bands == 1) {
                cells[0] = 9;
                cells[1] = 10;
                cells[2] = 11;
            } else {
                cells[0] = 6;
                cells[1] = 7;
                cells[2] = 8;
            }
            for (k = 0; k < sizeof(cells) / sizeof(cells[0]); k++) {
                if ((int)tag->width <= 50) {
                    x = 0;
                } else {
                    x = k * (tag->width - 50) / 2;
                }
                OamBuffer_AddSpriteAtWithPaletteAndPriority(Oam_GetMainBuffer(), G_0235ed70, &G_0233b6e4, cells[k], x, y, G_0239c930.entries[tagIndex].kind, 1);
            }
        }
        tagIndex = ChatLog_PrevIndex(tagIndex);
    }
    NameTagCache_Purge();
    if (G_0239c930.count > 0) {
        bottom = G_0239c930.scroll >> 3;

        if (G_0239c930.scroll & 3) {
            count = 24;
        } else {
            bottom = ChatLog_PrevIndex(bottom);
            count = 23;
        }
        row = bottom;
        for (; count > 0; count--) {
            row = ChatLog_PrevIndex(row);
            if (G_0239c930.entries[row].image == NULL || G_0239c930.head == ChatLog_NextIndex(row)) {
                row = ChatLog_NextIndex(row);
                break;
            }
        }
        top = ChatLog_UnwrapIndex(row);
        bottom = ChatLog_UnwrapIndex(bottom);
        do {
            if (!GetDrawnRange(&oldest, &newest, &drawn)) {
                break;
            }
            oldest = ChatLog_UnwrapIndex(oldest);
            newest = ChatLog_UnwrapIndex(newest);
            if (oldest > top) {
                G_0239c930.unk_1c = ChatLog_PrevIndex(G_0239c930.unk_1c);
            }
            if (newest < bottom) {
                G_0239c930.unk_1c = ChatLog_NextIndex(G_0239c930.unk_1c);
            }
        } while (oldest > top || newest < bottom);
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on

BOOL ChatLog_StepCursor(int direction, BOOL scrollView)
{
    ChatLogEntry newer;
    ChatLogEntry older;
    BOOL atScroll = FALSE;
    int index;
    int start = G_0239c930.cursor;

    index = start;
    if (G_0239c930.scroll == start * 8) {
        atScroll = TRUE;
    }
    if (direction > 0) {
        if (G_0239c930.head == start) {
            return FALSE;
        }
        newer = G_0239c930.entries[start];
        while (newer.image == G_0239c930.entries[index].image) {
            index = ChatLog_NextIndex(index);
            G_0239c930.cursor = index;
            if (index == ChatLog_NextIndex(G_0239c930.head)) {
                G_0239c930.cursor = start;
                break;
            }
        }
    } else if (direction < 0) {
        index = ChatLog_PrevIndex(start);
        G_0239c930.cursor = index;
        older = G_0239c930.entries[index];
        while (older.image == G_0239c930.entries[index].image) {
            index = ChatLog_PrevIndex(index);
            G_0239c930.cursor = index;
            if (index == G_0239c930.head) {
                G_0239c930.cursor = start;
                break;
            }
        }
        index = G_0239c930.cursor;
        if (G_0239c930.entries[index].image == NULL) {
            G_0239c930.cursor = start;
            return FALSE;
        }
        if (index != start) {
            G_0239c930.cursor = ChatLog_NextIndex(index);
        }
    }
    if (atScroll && scrollView) {
        G_0239c930.scroll = G_0239c930.cursor * 8;
    } else if (scrollView) {
        G_0239c930.cursor = start;
    }
    return TRUE;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on

#define VISIBLE_ROWS        25
#define ROW_CHAR_BYTES      0x400
#define ROW_MAP_BYTES       0x40
#define REG_BG1OFS        (*(vu32 *)0x04000014)
#define REG_BG2OFS        (*(vu32 *)0x04000018)
#define BG_VOFS_MASK        0x01ff0000

void ChatLog_LoadVisibleRows(void)
{
    u8 *images = G_0239c930.images;
    u8 *maps = G_0239c930.unk_10;
    int fine = G_0239c930.scroll & 7;
    int index = G_0239c930.scroll >> 3;
    int position = ChatLog_IndexToPosition(index);
    int row;

    for (row = 0; row < VISIBLE_ROWS; row++) {
        if (position >= 0) {
            DC_StoreRange((images + index * ROW_CHAR_BYTES), ROW_CHAR_BYTES);
            GX_LoadBG1Char(images + index * ROW_CHAR_BYTES, (24 - row) * ROW_CHAR_BYTES, ROW_CHAR_BYTES);
            DC_StoreRange((maps + index * ROW_MAP_BYTES), ROW_MAP_BYTES);
            GX_LoadBG2Scr(maps + index * ROW_MAP_BYTES, (24 - row) * ROW_MAP_BYTES, ROW_MAP_BYTES);
        } else {
            MIi_CpuClearFast(0, G2_GetBG1CharPtr() + (24 - row) * ROW_CHAR_BYTES, ROW_CHAR_BYTES);
            MIi_CpuClearFast(0, G2_GetBG2ScrPtr() + (24 - row) * ROW_MAP_BYTES, ROW_MAP_BYTES);
        }
        index = ChatLog_PrevIndex(index);
        position--;
    }
    REG_BG1OFS = ((fine + 4) << 16) & BG_VOFS_MASK;
    REG_BG2OFS = (fine << 16) & BG_VOFS_MASK;
}
#pragma pop

void ChatLog_JumpToHead(void)
{
    G_0239c930.cursor = G_0239c930.head;
    G_0239c930.unk_1c = G_0239c930.head;
}
