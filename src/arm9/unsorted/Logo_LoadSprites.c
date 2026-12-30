// flags: -O4,p
#include "include/logo.h"
#include "include/oam_buffer.h"
#include "include/nitro/gx/gx_load.h"
#include "include/nitro/os/cache.h"

#pragma push
#pragma thumb on
#pragma optimize_for_size on

extern u8 G_0238e230[];
extern u8 G_0238e5d0[];
extern const u16 G_0233a030[];
typedef struct LogoWork { u8 pixels[0x3a0]; u8 temp[0x700]; OamEntry entries[26]; } LogoWork;

#define LOGO ((LogoWork *)G_0238e230)

void Logo_LoadSprites(void)
{
    int i;
    int j;

    Logo_Decode((void *)0x02fffec0, G_0238e230, 8, G_0238e5d0);
    DC_StoreRange(G_0238e230, 0x3a0);
    for (i = 0; i < 26; i++) {
        GX_LoadOBJ(G_0238e230 + i * 0x20, 0x1d000 + (i << 7), 0x20);
    }
    GX_LoadOBJPltt(G_0233a030, 0x1f0, 2);
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 13; j++) {
            LOGO->entries[i * 13 + j].attr01 = ((j * 8) & 0x1ff) << 16 | ((i * 8) & 0xff);
            LOGO->entries[i * 13 + j].attr2 = (j + i * 13 + 0x3a0) | 0xf000;
        }
    }
}
#pragma pop
