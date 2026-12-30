#ifndef NITRO_GX_GX_H
#define NITRO_GX_GX_H

// NitroSDK gx: display control, power and the main/sub engine setup.

#include "include/nds/types.h"

#ifdef __cplusplus
extern "C" {
#endif

void GX_Init(void);
s32 GX_VBlankIntr(BOOL enable);
void GX_DispOff(void);
void GX_DispOn(void);
void GX_SetGraphicsMode(u32 dispMode, u32 bgMode, u32 bg0As3d);
void GXS_SetGraphicsMode(u32 bgMode);

void GX_InitGXState(void);

#ifdef __cplusplus
}
#endif

#endif // NITRO_GX_GX_H
