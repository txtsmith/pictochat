// flags: -O4,p
#include "include/nds/types.h"
#include "include/spi_regs_arm7.h"

extern void FUN_022cdf4c(void *, int, int);
extern void WVRi_InitWireless(int);
extern u8 G_02316d68[];
extern u8 G_02316d78[];

void WVR_Begin(int a0)
{
    *(int *)(G_02316d68 + 0x4) = 0;
    *(int *)(G_02316d68 + 0x8) = a0;
    FUN_022cdf4c(G_02316d78, 0, 164);
    WVRi_InitWireless(a0);
    *(u8 *)G_02316d68 = 3;
}

extern void FUN_022cdf80(int, int, int);
extern void FUN_022cdf90(int);

void WVR_Shutdown(void)
{
    int t0;
    t0 = REG_POWCNT2;
    REG_POWCNT2 = t0 & ~2;
    FUN_022cdf80(1, t0 & ~2, 0x4000304);
    FUN_022cdf90(1);
}

#pragma push
#pragma thumb on
#pragma dont_inline on

extern void FUN_022ce000(void *a, void *b, int c, int d);
extern u32 G_023179dc[], wmStack_023179dc[], G_02316e1c[];

void WVRi_InitWireless(int arg)
{
    struct { void *a; void *b; int c; int d; u32 pad[3]; int e; int f; int g; int h; void *i; int j; } p;
    int q[7];

    p.a = G_023179dc;
    p.b = wmStack_023179dc;
    p.c = 0x600;
    p.f = 0;
    p.h = arg;
    p.i = G_02316e1c;
    p.j = 0x1c0;
    p.d = 4;
    p.e = 0x40;
    q[4] = 5;
    q[0] = 3;
    p.g = 8;
    q[1] = 7;
    q[3] = 9;
    q[5] = 8;
    q[2] = 3;
    q[6] = 4;
    FUN_022ce000(&p, q, 4, 3);
}
#pragma pop
