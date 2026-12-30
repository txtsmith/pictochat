// flags: -O4,p
#include "include/nitro/snd/snd.h"
#include "include/nitro/os/systemCall.h"
#include "include/os_wram_arm7.h"
#include "include/nitro/pxi/fifo.h"
#include "include/os_alarm.h"
#include "include/pxi_fifo.h"
#include "include/nds/types.h"
#include "include/os_spinlock.h"
#include "include/os_tick.h"
#include "include/os_irq.h"
#include "include/ctrdg_sp_arm7.h"

// Slot 2 state.
extern OSAlarm G_03807064;
typedef struct CtrdgSp { u16 lockId; u16 pad; int state; int inited; u32 xc[2]; int libInit; u32 header; u32 x1c[3]; int headerReady; u32 pad2; OSAlarm alarm; } CtrdgSp;
extern CtrdgSp G_03807034;
extern void FUN_022cc6a0(void);
// The PXI callbacks at their run addresses (Thumb).
extern void FUN_038040e5(PXIFifoTag tag, u32 data, BOOL err);
extern void FUN_03804109(PXIFifoTag tag, u32 data, BOOL err);
extern void FUN_03804141(PXIFifoTag tag, u32 data, BOOL err);
extern void FUN_038042c9(PXIFifoTag tag, u32 data, BOOL err);

extern u8 G_0380702c[];
extern u8 G_03807030[];

void CTRDGi_InitCommon(void)
{
    int l0;
    l0 = 0;
    SVC_CpuSet((u8 *)&l0, G_03807030, 0x5000001);
    *(s16 *)(G_0380702c + 0x6) = FUN_022c09d4();
}

#pragma push
#pragma optimize_for_size on
#pragma push
#pragma dont_inline on
void CTRDGi_SendtoPxi(u32 data)
{
    while (PXI_SendWordByFifo(13, data, 0) != 0) {
        SVC_WaitByLoop(1);
    }
}
#pragma pop
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on

void CTRDG_Init(void)
{
    s32 id;

    FUN_022c094c();
    FUN_022c0958();
    FUN_022c728c(&G_03807064);
    if (!G_03807034.libInit) {
        G_03807034.libInit = 1;
        CTRDGi_InitCommon();
        id = FUN_022c09d4();
        if (id != -3) {
            G_03807034.lockId = id;
            PXI_Init();
            PXI_SetFifoRecvCallback(13, FUN_038040e5);
            CTRDGi_InitModuleInfo();
            PXI_SetFifoRecvCallback(13, FUN_03804109);
            PXI_SetFifoRecvCallback(16, FUN_03804141);
            PXI_SetFifoRecvCallback(17, FUN_038042c9);
        }
    }
}
#pragma pop

#pragma push
#pragma optimize_for_size on
#pragma opt_lifetimes off
#pragma opt_propagation off
#pragma thumb on

extern void FUN_022cc630(u16 lockId);
extern void FUN_022cc63c(u16 lockId);
extern void FUN_022cc648(u16 lockId);

#define REG_POSTFLG (*(vu16 *)0x04000300)
#define REG_IME (*(vu16 *)0x04000208)
#define CARTRIDGE_HEADER 0x08000000
#define MAIN_MEMORY 0x02000000
#define LOGO_WORDS 78

typedef struct { u32 startAddress; u16 logo[LOGO_WORDS]; } CtrdgHeader;
typedef struct { u8 unk_0[5]; u8 isAgbCartridge : 1; u8 unk_5_1 : 7; } CtrdgModuleInfo;

// Compares the cartridge's logo with the one in the header copy the ARM9 sent, and stores the answer.
void CTRDGi_InitModuleInfo(void)
{
    OSIrqMask mask;
    CtrdgHeader *rom;
    u16 id;
    CtrdgHeader *header;
    u16 *romLogo;
    u16 bits;
    int i;
    u16 ime;
    CtrdgModuleInfo *info;
    BOOL ok;

    if (G_03807034.inited) {
        return;
    }
    G_03807034.inited = 1;
    if (!(REG_POSTFLG & 1)) {
        return;
    }
    mask = FUN_022c0a38(0x40000);
    ime = REG_IME;
    REG_IME = 1;
    while (G_03807034.headerReady != 1) {
        SVC_WaitByLoop(0x100);
    }
    ok = TRUE;
    header = (CtrdgHeader *)(MAIN_MEMORY + (((G_03807034.header & 0x01ffffc0) >> 6) << 5));
    rom = (CtrdgHeader *)CARTRIDGE_HEADER;
    romLogo = rom->logo;
    id = FUN_022c09d4();
    FUN_022cc630(id);
    for (i = 0; i < LOGO_WORDS; i++) {
        // The debugger and cartridge key bits may differ.
        bits = 0xffff;
        if (i == 76) {
            bits = bits ^ 0x84;
        } else if (i == 77) {
            bits = bits ^ 3;
        }
        if ((bits & header->logo[i]) != romLogo[i]) {
            ok = FALSE;
            break;
        }
    }
    FUN_022cc63c(id);
    FUN_022cc648(id);
    info = (CtrdgModuleInfo *)0x02fffc30;
    info->isAgbCartridge = ok;
    CTRDGi_SendtoPxi(1);
    REG_IME;
    REG_IME = ime;
    FUN_022c0a38(mask);
}
#pragma pop

#pragma push
#pragma optimize_for_size on
#pragma thumb on

void CTRDGi_CallbackForInitModuleInfo(PXIFifoTag tag, u32 data, BOOL err)
{
    if ((data & 0x3f) == 1) {
        G_03807034.header = data;
        G_03807034.headerReady = 1;
    } else {
        FUN_022c09ac();
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma optimize_for_size on

void CTRDGi_CallbackForTerminate(PXIFifoTag tag, u32 data)
{
    if ((data & 0x3f) == 2) {
        CTRDG_VibPulseEdgeUpdate(NULL);
        SND_BeginSleep();
        FUN_022cc6a0();
        FUN_022c09ac();
    } else {
        FUN_022c09ac();
    }
}
#pragma pop

extern void FUN_0380414c(int);

void CTRDGi_CallbackForVib(int a0, int a1)
{
    FUN_0380414c(a1);
}

#pragma push
#pragma optimize_for_size on
#pragma thumb on

extern void FUN_022c9b24(OSAlarm *);
extern u16 FUN_022cc814(OSLockWord *); extern s32 FUN_022cc820(u16); extern s32 FUN_022cc82c(u16);
extern void FUN_022c9bc4(OSAlarm *, OSTick, OSAlarmHandler, void *);
extern void FUN_0380414d(void *);

#define VIB_WRITE(v) (*(volatile u16 *)0x08001000 = (v))

void CTRDG_VibPulseEdgeUpdate(CtrdgVib *v)
{
    u32 state;
    int locked;
    int done;

    if (v && !v->x0) {
        v->x44++;
        if (v->x40 && v->x44 > v->x40) {
            v = NULL;
        }
    }
    if (!v || !v->x3c) {
        state = FUN_022c6f28();
        if (G_03807034.state == 2) {
            done = 0;
            while (!done) {
                locked = FUN_022cc814((OSLockWord *)0x02ffffe8) & 0x80;
                if (locked || !FUN_022cc820(G_03807034.lockId)) {
                    G_03807034.state = 0;
                    VIB_WRITE(0);
                    done = 1;
                    if (!locked) {
                        FUN_022cc82c(G_03807034.lockId);
                    }
                } else {
                    FUN_022c7394(0x80e8);
                }
            }
        }
        FUN_022c9b24(&G_03807064);
        FUN_022c6f34(state);
    } else if (v) {
        locked = FUN_022cc814((OSLockWord *)0x02ffffe8) & 0x80;
        if (locked || !FUN_022cc820(G_03807034.lockId)) {
            if (v->x0 == v->x4) {
                G_03807034.state = 0;
                VIB_WRITE(0);
                FUN_022c9bc4(&G_03807064, v->x8, FUN_0380414d, v);
                v->x0 = 0;
            } else if (v->x0 & 1) {
                G_03807034.state = 0;
                VIB_WRITE(0);
                FUN_022c9bc4(&G_03807064, v->off[v->x0 / 2], FUN_0380414d, v);
                v->x0++;
            } else {
                G_03807034.state = 2;
                VIB_WRITE(2);
                FUN_022c9bc4(&G_03807064, v->on[v->x0 / 2], FUN_0380414d, v);
                v->x0++;
            }
            if (!locked) {
                FUN_022cc82c(G_03807034.lockId);
            }
        } else {
            FUN_022c9bc4(&G_03807064, 0x20b, FUN_0380414d, v);
        }
    }
}
#pragma pop
