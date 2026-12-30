// flags: -O4,p
#include "include/text_sprite.h"
#include "include/oam_buffer.h"

#pragma push
#pragma dont_inline on
#pragma optimize_for_size on

/* attr0 shape bits | attr1 size bits << 16, as one word of an OamEntry. */
#define OAM_SHAPE_SQUARE 0x0000
#define OAM_SHAPE_WIDE   0x4000
#define OAM_SHAPE_TALL   0x8000
#define OAM_SIZE(n)      ((n) << 30)

int Oam_GetTileCount(int shapeSize)
{
    switch (shapeSize) {
    case OAM_SHAPE_SQUARE | OAM_SIZE(0):
        return 1;
    case OAM_SHAPE_WIDE | OAM_SIZE(0):
    case OAM_SHAPE_TALL | OAM_SIZE(0):
        return 2;
    case OAM_SHAPE_SQUARE | OAM_SIZE(1):
    case OAM_SHAPE_WIDE | OAM_SIZE(1):
    case OAM_SHAPE_TALL | OAM_SIZE(1):
        return 4;
    case OAM_SHAPE_WIDE | OAM_SIZE(2):
    case OAM_SHAPE_TALL | OAM_SIZE(2):
        return 8;
    case OAM_SHAPE_SQUARE | OAM_SIZE(2):
        return 16;
    case OAM_SHAPE_WIDE | OAM_SIZE(3):
    case OAM_SHAPE_TALL | OAM_SIZE(3):
        return 32;
    case OAM_SHAPE_SQUARE | OAM_SIZE(3):
        return 64;
    }
    return 0;
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on
#pragma always_inline on

static inline void Oam_SetEntry(OamEntry *entry, int x, int y, int priority, int objMode, u32 objSize, int charNo, int palette)
{
    entry->attr01 = objMode << 10 | (y & 0xff) | objSize | (x & 0x1ff) << 16;
    entry->attr2 = charNo | priority << 10 | palette << 12;
}

extern OamBuffer G_0236ced8;
extern void OamBuffer_AddEntry(OamBuffer *buffer, const OamEntry *entry, int count);

void TextSprite_Draw(TextSprite *sprite, int x, int y, int priority, int objMode)
{
    OamEntry entry;
    OamBuffer *buffer = sprite->canvas->isMainScreen ? &G_0236c8a8.main : &G_0236ced8;
    int tiles;
    int cell;
    int width;
    int height;
    int i;
    int j;

    tiles = Oam_GetTileCount(sprite->objSize) / 4;
    x += (s16)sprite->x;
    y += (s16)sprite->y;
    Oam_GetObjDimensions(sprite->objSize, &width, &height);
    cell = 0;
    for (i = 0; i < sprite->cellsY; i++) {
        for (j = 0; j < sprite->cellsX; j++) {
            Oam_SetEntry(&entry, x + width * j, y + height * i, priority, objMode, sprite->objSize, sprite->charNo + tiles * cell, sprite->palette);
            OamBuffer_AddEntry(buffer, &entry, 0);
            cell++;
        }
    }
}
#pragma pop
