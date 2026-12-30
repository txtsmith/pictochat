// flags: -O4,s
#include "include/spi_sp_arm7.h"
#include "include/os_wram_arm7.h"
#include "include/sp_main.h"
#include "include/nitro/os/systemCall.h"

extern int D_03806e9c;                      // the PM blink state
extern u8 G_03804318[];
extern u32 G_038049ec, G_038049f0, G_038049f4;
extern void FUN_037f87f8(void);             // Main_BootStub

#pragma push
// ORs bits into the ARM9/ARM7 handshake word at 0x02fff890 while holding
// the lock word in front of it, with interrupts off. The unused REG_IME
// read before the restore is what an inlined OS_RestoreIrq leaves behind.

#pragma thumb on
#define REG_IME (*(volatile unsigned short *)0x04000208)
extern unsigned short Main_DisableIrq(void);
void Main_SetSyncFlags(unsigned int bits)
{
    SpSyncArea *sync = &SP_BOOT_INFO->sync;
    unsigned short ime = Main_DisableIrq();
    unsigned short prev;
    FUN_022c0a98(0xae, &sync->lock, 0);
    sync->flags |= bits;
    FUN_022c0aa4(0xae, &sync->lock, 0);
    prev = REG_IME;
    REG_IME = ime;
}
#pragma pop

#pragma push
// PXI receive callback (registered for tag 2 by NitroSpMain): turns the
// ARM9's command into the boot state the main loop should publish next.

#pragma thumb on
void Main_OnPxiCommand(int tag, unsigned int data)
{
    if (data == 3)
        SP_MAIN_WORK->nextState = 7;
    else if (data == 7)
        SP_MAIN_WORK->nextState = 6;
    else if (data == 4)
        SP_MAIN_WORK->nextState = 10;
    else if (data == 8)
        SP_MAIN_WORK->nextState = 9;
    else if (data == 9)
        SP_MAIN_WORK->nextState = 14;
}
#pragma pop

#pragma push
// Callback NitroSpMain hands to FUN_022d7c14: asks the main loop for
// state 7, the reset path.

#pragma thumb on
void Main_OnResetRequest(void)
{
    SP_MAIN_WORK->nextState = 7;
}
#pragma pop

#pragma push
// V-blank handler: runs PM_SelfBlinkProc when it is enabled, then sets the
// V-blank bit of the IRQ check flag at 0x0380fff8.

#pragma thumb on
void Main_VBlankIntr(void)
{
    if (*(int *)&D_03806e9c != 0)
        PM_SelfBlinkProc();
    *(volatile unsigned int *)0x0380fff8 |= 1;
}
#pragma pop

#pragma push
// Copy thread started by NitroSpMain. On request it first reads the 3-byte
// length word, then copies romSize bytes from the card in 0x2000-byte chunks
// under the card lock, sleeping two ticks between chunks.

#pragma thumb on
void Main_RomLoadThread(void *arg)
{
    int left;
    int chunk;
    for (;;) {
        if (SP_MAIN_WORK->romPending != 0) {
            SP_MAIN_WORK->romSize = 0;
            SPI_Lock(SP_MAIN_WORK->cardLockId);
            NVRAM_ReadDataBytes(SP_MAIN_WORK->romSrc, 3, (u8 *)&SP_MAIN_WORK->romSize);
            SPI_Unlock(SP_MAIN_WORK->cardLockId);
            SP_MAIN_WORK->romSize >>= 2;
            if (SP_MAIN_WORK->romSize > SP_MAIN_WORK->romSizeMax)
                for (;;) {
                }
        }
        left = SP_MAIN_WORK->romSize;
        for (;;) {
            chunk = 0x2000;
            if (left < 0x2000)
                chunk = left;
            SPI_Lock(SP_MAIN_WORK->cardLockId);
            NVRAM_ReadDataBytes(SP_MAIN_WORK->romSrc, chunk, (void *)SP_MAIN_WORK->romDest);
            SPI_Unlock(SP_MAIN_WORK->cardLockId);
            SP_MAIN_WORK->romSrc += chunk;
            SP_MAIN_WORK->romDest += chunk;
            left -= chunk;
            if (left == 0)
                break;
            FUN_022c0bb0(2);
        }
        SP_MAIN_WORK->busy = 0;
        FUN_022c0bbc(NULL);
    }
}
#pragma pop

#pragma push
// HAND-ASM PRIMITIVE: BIOS call 0x1d (GetBootProcs); stores the three
// returned pointers XOR-scrambled with the key word at G_03804318+0x34.

#pragma thumb on
asm void Main_GetBootProcs(void)
{
    swi 0x1d
    nop
    ldr r2, =G_03804318
    ldr r2, [r2, #0x34]
    eor r1, r2
    ldr r2, =G_038049f0
    str r1, [r2]
    eor r1, r0
    ldr r2, =G_038049ec
    str r1, [r2]
    eor r1, r3
    ldr r2, =G_038049f4
    str r1, [r2]
    bx lr
}
#pragma pop

// Tables of Main_PatchBootEntry: ARM instructions of a routine in the ARM7 image of
// the program to start, which waits on the wireless RF status register, and what to
// put in place of them. They are data here; nothing runs them where they are. The
// code below reads them by their address in WRAM.
// The two words that end an ARM9 module parameter block. The word before them is
// the SDK version the program was built with.
const u32 Main_NitroCodePattern[2] = {
    0xdec00621,
    0x2106c0de,
};

// The replacement for the wait Main_WaitPatternA finds.
const u32 Main_WaitPatchA[5] = {
    0xe3500005, // cmp r0, #5
    0x3a000002, // blo +4 words
    0xe1d100b0, // ldrh r0, [r1]
    0xe3500008, // cmp r0, #8
    0x9afffff6, // bls -8 words
};

// The replacement for the wait Main_WaitPatternB finds.
const u32 Main_WaitPatchB[5] = {
    0xe3500005, // cmp r0, #5
    0x312fff1e, // bxlo lr
    0xe1d100b0, // ldrh r0, [r1]
    0xe3500008, // cmp r0, #8
    0x9afffff6, // bls -8 words
};

// The routine to patch, as one version of the SDK library has it.
const u32 Main_WaitPatternA[14] = {
    0xe1d100b0, // ldrh r0, [r1]
    0xe3500006, // cmp r0, #6
    0x0afffff9, // beq -5 words
    0xe1d100b0, // ldrh r0, [r1]
    0xe3500005, // cmp r0, #5
    0x0afffff6, // beq -8 words
    0xe3a01000, // mov r1, #0
    0xe59f0068, // ldr r0, [pc, #0x68]
    0xe1c010b0, // strh r1, [r0]
    0xe59f0064, // ldr r0, [pc, #0x64]
    0xe1c010b0, // strh r1, [r0]
    0xe59f004c, // ldr r0, [pc, #0x4c]
    0xe5900000, // ldr r0, [r0]
    0xe2800c03, // add r0, r0, #0x300
};

// The same routine in another version.
const u32 Main_WaitPatternB[14] = {
    0xe59f1028, // ldr r1, [pc, #0x28]
    0xe59f2028, // ldr r2, [pc, #0x28]
    0xe1d200b0, // ldrh r0, [r2]
    0xe2100001, // ands r0, r0, #1
    0x1afffffc, // bne -2 words
    0xe1d100b0, // ldrh r0, [r1]
    0xe3500006, // cmp r0, #6
    0x0afffff9, // beq -5 words
    0xe1d100b0, // ldrh r0, [r1]
    0xe3500005, // cmp r0, #5
    0x0afffff6, // beq -8 words
    0xe12fff1e, // bx lr
    0x04808214, // W_RF_STATUS
    0x0480819c, // W_RF_PINS
};

#pragma push
// Before a reset: if the ARM9 image is one it knows, finds the routine to
// patch in this ARM7 image and either patches it in place or stages the
// patch plus Main_BootStub at 0x02fff800 and points the ARM7 entry
// (0x02fffe34) at the stub, so the patch lands after the next load.

#pragma thumb on
extern const unsigned int G_0380431c[];
extern const unsigned int G_03804324[];
extern const unsigned int G_03804338[];
extern const unsigned int G_0380434c[];
extern const unsigned int G_03804384[];
void Main_PatchBootEntry(void)
{
    unsigned int *hit;
    int ok;
    unsigned int *dst;
    const unsigned int *patch;
    const unsigned int *stub;
    int i;
    unsigned int target;
    unsigned int base;

    hit = Main_FindPattern(G_0380431c, 2, -4);
    if (hit == 0) {
        ok = 0;
    } else if (*hit >= 0x03000000) {
        if (*hit < 0x03004f4c)
            goto good;
        ok = 0;
    } else {
        if (*hit < 0x02027533)
            goto good;
        ok = 0;
    }
    goto done;
good:
    ok = 1;
done:
    if (ok == 0)
        return;

    patch = G_03804338;
    hit = Main_FindPattern(G_03804384, 14, 0x18);
    if (hit == 0) {
        patch = G_03804324;
        hit = Main_FindPattern(G_0380434c, 14, 4);
    }
    if (hit == 0)
        return;

    if (*(unsigned char *)0x02fff87a == 1) {
        SVC_CpuSetFast(patch, hit, 5);
        return;
    }
    if (*(unsigned short *)0x02fffc40 == 2)
        base = *(unsigned int *)0x02fffe38;
    else
        base = *(unsigned int *)0x02fff860;
    target = (unsigned int)hit - 0x022c0000 + base;

    dst = (unsigned int *)0x02fff800;
    stub = (const unsigned int *)FUN_037f87f8;
    for (i = 0; i < 5; i++)
        *dst++ = *patch++;
    *dst++ = target;
    *dst++ = *(unsigned int *)0x02fffe34;
    for (i = 0; i < 10; i++)
        *dst++ = *stub++;
    *(unsigned int *)0x02fffe34 = 0x02fff81c;
}
#pragma pop

void *Main_FindPattern(const u32 *pattern, int count, int offset)
{
    u32 *p;
    u32 left;
    const u32 *a;
    u32 *b;
    int n;
    u32 v;
    u32 w;

    if (pattern == G_0380431c) {
        p = (u32 *)((u32 *)0x02fffe24)[0];
        left = ((u32 *)0x02fffe24)[2] - (((u32 *)0x02fffe24)[0] - ((u32 *)0x02fffe24)[1]);
    } else {
        left = *(u32 *)0x02fffe3c;
        p = (u32 *)0x022c0000;
    }
    left >>= 2;
    count--;
    while (left-- != 0) {
        v = *p++;
        if (v == pattern[0]) {
            a = pattern + 1;
            b = p;
            n = count;
            if ((int)left < count) {
                break;
            }
            while (n-- != 0) {
                w = *a++;
                if (w != *b++) {
                    break;
                }
            }
            if (n < 0) {
                return (u8 *)(p - 1) + offset;
            }
        }
    }
    return NULL;
}

#pragma push
#pragma thumb off
// HAND-ASM PRIMITIVE: position-independent stub that Main_PatchBootEntry
// copies to 0x02fff81c. It copies the five staged patch words to the saved
// target with BIOS CpuSet and jumps to the real ARM7 entry.

asm void Main_BootStub(void)
{
    sub r0, pc, #0x24
    ldr r1, [pc, #-0x14]
    mov r2, #5
    swi 0xc0000
    ldr ip, [pc, #-0x1c]
    mov lr, ip
    mov r0, #0
    mov r1, r0
    mov r2, r0
    bx ip
}
#pragma pop
