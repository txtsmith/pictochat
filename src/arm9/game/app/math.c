// flags: -O4,p
#include "include/game_common.h"
#include "include/nds/types.h"

#pragma push
#pragma thumb on
#pragma optimize_for_size on

typedef struct TiledBitmapHdr { u16 *pixels; u16 width; u16 height; } TiledBitmapHdr;

void TiledBitmap_DrawPixel(TiledBitmapHdr *bitmap, int x, int y, int color)
{
    int tileX = x >> 3;
    int tileY = y >> 3;
    int px = x & 3;
    int half = (x >> 2) & 1;
    int row = y & 7;
    int stride = bitmap->width * 16 / 8;
    u16 *p = bitmap->pixels;

    if (x <= bitmap->width && y <= bitmap->height) {
        p += tileX * 16 + stride * tileY;
        p += half + row * 2;
        *p = (*p & ~(0xf << (px * 4))) | (((u8)color & 0xf) << (px * 4));
    }
}
#pragma pop

#pragma push
#pragma optimize_for_size on

int Math_AbsDiff(int a, int b)
{
    if (a > b) {
        return a - b;
    }
    return b - a;
}
#pragma pop
