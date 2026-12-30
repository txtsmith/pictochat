// The ARM7 side of the Game Pak library (slot 2) and the rumble pulse timer.
#ifndef CTRDG_SP_ARM7_H
#define CTRDG_SP_ARM7_H

#include "include/nds/types.h"
#include "include/pxi_fifo.h"

typedef struct CtrdgVib { u32 x0, x4, x8, on[6], off[6], x3c, x40, x44; } CtrdgVib;

void CTRDG_Init(void);
void CTRDGi_InitCommon(void);
void CTRDGi_SendtoPxi(u32 data);
void CTRDGi_InitModuleInfo(void);
void CTRDGi_CallbackForInitModuleInfo(PXIFifoTag tag, u32 data, BOOL err);
void CTRDGi_CallbackForSetPhi(PXIFifoTag tag, u32 data, BOOL err);
void CTRDG_VibPulseEdgeUpdate(CtrdgVib *v);

#endif
