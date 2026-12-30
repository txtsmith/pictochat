// flags: -O4,p
#include "include/name_tag_cache.h"

#pragma thumb on
#pragma optimize_for_size on

// The member whose name plate on the status line covers x, or NULL.
SubTextSlot *SubTextSlot_FindAt(int x)
{
    int i;
    int left = G_0239f4f8[0].y + 0x15;
    SubTextSlot *slots;
    int tiles;
    int width;
    int right;

    slots = G_0239f4f8;
    for (i = 0; i < (int)G_0239f4f4; i++) {
        width = slots[i].sprite.width;
        tiles = ((width + 2) & ~7) / 8;
        right = slots[i].y + 0x1b + (tiles + 1) * 8;
        if (((width + 7) & ~7) - tiles * 8 < 4) {
            do {
                right -= 4;
            } while (0);
        }
        if (left < x && x <= right) {
            return &G_0239f4f8[i];
        }
        left = right;
    }
    return NULL;
}
