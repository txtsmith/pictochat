// flags: -O4,s
#include "include/os_thread.h"
#include "include/spi_sp_arm7.h"
#include "include/os_wram_arm7.h"
#include "include/os_irq.h"
#include "include/spi_regs_arm7.h"

#pragma push
#pragma thumb on

extern u16 micWords_03806fe0[16];

#define micWords micWords_03806fe0
#define REG_TM3CNT_H (*(volatile u16 *)0x0400010e)

void MIC_Init(void)
{
    int i;

    micWork.status = 0;
    for (i = 0; i < SPI_PXI_WORD_NUM; i++) {
        micWords[i] = 0;
    }
    REG_TM3CNT_H &= ~0x80;
}
#pragma pop

#pragma push
#pragma thumb on

#define REG_TM3CNT_L (*(volatile u16 *)0x0400010c)

void MIC_AnalyzeCommand(u32 data)
{
    int i;
    u16 command;
    u32 state;
    u32 address;
    u32 size;

    if (data & SPI_PXI_START) {
        for (i = 0; i < SPI_PXI_WORD_NUM; i++) {
            micWords[i] = 0;
        }
    }
    micWords[SPI_PXI_INDEX(data)] = data;
    if (!(data & SPI_PXI_END)) {
        return;
    }
    command = SPI_PXI_COMMAND(micWork.command[0]);
    switch (command) {
    case 0x40:
        if (!SPIi_SetEntry(SPI_TYPE_MIC, command, 1, micWork.command[0] & 0xff)) {
            SPIi_ReturnResult(command, SPI_RESULT_EXCLUSIVE);
        }
        SPI_MIC_LAST_SAMPLE = 0;
        SPI_MIC_LAST_ADDRESS = 0;
        break;
    case 0x41:
        if (micWork.status != 0) {
            SPIi_ReturnResult(command, SPI_RESULT_ILLEGAL_STATUS);
            return;
        }
        micWork.flags = micWork.command[0] & 0xff;
        address = (micWork.command[1] << 16) | micWork.command[2];
        if (address < 0x02000000 || address >= 0x02400000) {
            SPIi_ReturnResult(command, SPI_RESULT_INVALID_PARAMETER);
            return;
        }
        micWork.buffer = (u8 *)address;
        size = (micWork.command[3] << 16) | micWork.command[4];
        if (address + size > 0x02400000) {
            SPIi_ReturnResult(command, SPI_RESULT_INVALID_PARAMETER);
            return;
        }
        micWork.size = size;
        if (!MICi_SetSamplingRate((micWork.command[5] << 16) | micWork.command[6])) {
            SPIi_ReturnResult(command, SPI_RESULT_INVALID_PARAMETER);
            return;
        }
        micWork.position = 0;
        micWork.type = micWork.flags & 7;
        if (!SPIi_SetEntry(SPI_TYPE_MIC, command, 0)) {
            SPIi_ReturnResult(command, SPI_RESULT_EXCLUSIVE);
            return;
        }
        SPI_MIC_LAST_SAMPLE = 0;
        SPI_MIC_LAST_ADDRESS = 0;
        micWork.status = 1;
        break;
    case 0x42:
        if (micWork.status != 2) {
            SPIi_ReturnResult(command, SPI_RESULT_ILLEGAL_STATUS);
            return;
        }
        if (!SPIi_SetEntry(SPI_TYPE_MIC, command, 0)) {
            SPIi_ReturnResult(command, SPI_RESULT_EXCLUSIVE);
            return;
        }
        micWork.status = 3;
        REG_TM3CNT_H &= ~0x80;
        break;
    case 0x43:
        if (micWork.status != 2) {
            SPIi_ReturnResult(command, SPI_RESULT_ILLEGAL_STATUS);
            return;
        }
        if (!MICi_SetSamplingRate((micWork.command[1] << 16) | micWork.command[2])) {
            SPIi_ReturnResult(command, SPI_RESULT_INVALID_PARAMETER);
            return;
        }
        state = FUN_022c6f28();
        REG_TM3CNT_H &= ~0x80;
        REG_TM3CNT_L = micWork.timerCount;
        REG_TM3CNT_H = micWork.timerPrescale | 0xc0;
        FUN_022c6f34(state);
        SPIi_ReturnResult(command, SPI_RESULT_SUCCESS);
        break;
    default:
        SPIi_ReturnResult(command, SPI_RESULT_INVALID_COMMAND);
        break;
    }
}
#pragma pop

#pragma push
#pragma thumb on

BOOL MICi_SetSamplingRate(u32 cycles)
{
    if (cycles < 0x10000) {
        micWork.timerPrescale = 0;
        micWork.timerCount = 0x10000 - cycles;
        return TRUE;
    }
    if (cycles < 0x400000) {
        micWork.timerPrescale = 1;
        micWork.timerCount = 0x10000 - (cycles >> 6);
        return TRUE;
    }
    if (cycles < 0x1000000) {
        micWork.timerPrescale = 2;
        micWork.timerCount = 0x10000 - (cycles >> 8);
        return TRUE;
    }
    if (cycles < 0x4000000) {
        micWork.timerPrescale = 3;
        micWork.timerCount = 0x10000 - (cycles >> 10);
        return TRUE;
    }
    return FALSE;
}
#pragma pop

#pragma push
#pragma thumb on

extern void FUN_03803ac9(void);

void MIC_ExecuteProcess(SPIEntry *entry)
{
    u32 state;
    u16 sample;

    switch (entry->command) {
    case 0x40:
        state = FUN_022c6f28();
        if (!SPIi_CheckException(SPI_TYPE_MIC)) {
            FUN_022c6f34(state);
            SPIi_ReturnResult((u16)entry->command, SPI_RESULT_EXCLUSIVE);
            return;
        }
        SPIi_GetException(SPI_TYPE_MIC);
        FUN_022c6f34(state);
        if ((entry->arg[0] & 1) == 1) {
            sample = MIC_ExecSampling12();
            if (entry->arg[0] & 2) {
                sample ^= 0x8000;
            }
            SPI_MIC_LAST_SAMPLE = sample;
            SPI_MIC_LAST_ADDRESS = (u32)&SPI_MIC_LAST_SAMPLE;
        } else {
            sample = MIC_ExecSampling8();
            if (entry->arg[0] & 2) {
                sample ^= 0x80;
            }
            SPI_MIC_LAST_SAMPLE = sample;
            SPI_MIC_LAST_ADDRESS = (u32)&SPI_MIC_LAST_SAMPLE;
        }
        SPIi_ReturnResult((u16)entry->command, SPI_RESULT_SUCCESS);
        SPIi_ReleaseException(SPI_TYPE_MIC);
        break;
    case 0x41:
        if (micWork.status == 1) {
            micWork.sample = 0;
            micWork.pending = 0;
            state = FUN_022c6f28();
            FUN_022c09f8(0x40);
            MICi_SetIrqFunction(0x40, FUN_03803ac9);
            MIC_EnableMultipleInterrupt();
            REG_TM3CNT_L = micWork.timerCount;
            REG_TM3CNT_H = micWork.timerPrescale | 0xc0;
            FUN_022c6f34(state);
            SPIi_ReturnResult((u16)entry->command, SPI_RESULT_SUCCESS);
            micWork.status = 2;
        } else {
            SPIi_ReturnResult((u16)entry->command, SPI_RESULT_ILLEGAL_STATUS);
        }
        break;
    case 0x42:
        if (micWork.status == 3 || micWork.status == 4) {
            REG_TM3CNT_H &= ~0x80;
            state = FUN_022c6f28();
            MICi_SetIrqFunction(0x40, NULL);
            MIC_DisableMultipleInterrupt();
            FUN_022c6f34(state);
            if (micWork.status == 3) {
                SPIi_ReturnResult(0x42, SPI_RESULT_SUCCESS);
            } else {
                SPIi_ReturnResult(0x51, SPI_RESULT_SUCCESS);
            }
            micWork.status = 0;
        } else if (micWork.status == 3) {
            SPIi_ReturnResult(0x42, SPI_RESULT_ILLEGAL_STATUS);
        } else {
            SPIi_ReturnResult(0x51, SPI_RESULT_ILLEGAL_STATUS);
        }
        break;
    }
}
#pragma pop

#pragma push
#pragma thumb on

#define IRQ_CHECK_FLAGS (*(volatile u32 *)0x0380fff8)
#define REG_IF (*(volatile u32 *)0x04000214)

void MICi_TimerHandler(void)
{
    if ((micWork.type & 4) == 4) {
        micWork.sample = 0xffff;
    }
    if (!SPIi_CheckEntry() && SPIi_CheckException(SPI_TYPE_MIC)) {
        if ((micWork.type & 1) == 1) {
            micWork.sample = MIC_ExecSampling12();
            if (micWork.type & 2) {
                micWork.sample ^= 0x8000;
            }
        } else {
            micWork.sample = MIC_ExecSampling8();
            if (micWork.type & 2) {
                micWork.sample ^= 0x80;
            }
        }
    }
    if ((micWork.type & 1) == 1) {
        *(u16 *)(micWork.buffer + (micWork.position & ~1)) = micWork.sample;
        SPI_MIC_LAST_SAMPLE = micWork.sample;
        SPI_MIC_LAST_ADDRESS = (u32)(micWork.buffer + micWork.position);
        micWork.position += 2;
    } else {
        if (micWork.position & 1) {
            micWork.pending |= (micWork.sample << 8) & 0xff00;
            *(u16 *)(micWork.buffer + (micWork.position & ~1)) = micWork.pending;
            SPI_MIC_LAST_SAMPLE = micWork.pending;
            SPI_MIC_LAST_ADDRESS = (u32)(micWork.buffer + micWork.position);
        } else {
            micWork.pending = micWork.sample & 0xff;
        }
        micWork.position++;
    }
    if (micWork.position >= micWork.size) {
        micWork.position = 0;
        if ((micWork.flags & 0x10) == 0x10) {
            SPIi_ReturnResult(0x51, SPI_RESULT_SUCCESS);
        } else if (!SPIi_SetEntry(SPI_TYPE_MIC, 0x42, 0)) {
            SPIi_ReturnResult(0x51, SPI_RESULT_EXCLUSIVE);
        } else {
            micWork.status = 4;
            REG_TM3CNT_H &= ~0x80;
        }
    }
    IRQ_CHECK_FLAGS |= 0x40;
    REG_IF = 0x40;
}
#pragma pop

#pragma push
#pragma thumb on

#define SPI_Wait() while (REG_SPICNT & 0x80) {}
#define SPICNT_MIC 0x8a01
#define SPICNT_MIC_LAST 0x8201

u16 MIC_ExecSampling8(void)
{
    u16 data;

    SPI_Wait();
    REG_SPICNT = SPICNT_MIC;
    REG_SPIDATA = 0xec;
    SPI_Wait();
    data = MICi_ReceiveByte() << 8;
    REG_SPICNT = SPICNT_MIC_LAST;
    data |= MICi_ReceiveByte();
    return (data & 0x7f80) >> 7;
}
#pragma pop

#pragma push
#pragma thumb on

u16 MICi_ReceiveByte(void)
{
    REG_SPIDATA = 0;
    SPI_Wait();
    return (u16)(REG_SPIDATA & 0xff);
}
#pragma pop

#pragma push
#pragma thumb on

u16 MIC_ExecSampling12(void)
{
    u16 data;

    SPI_Wait();
    REG_SPICNT = SPICNT_MIC;
    REG_SPIDATA = 0xe4;
    SPI_Wait();
    data = MICi_ReceiveByte() << 8;
    REG_SPICNT = SPICNT_MIC_LAST;
    data |= MICi_ReceiveByte();
    return (data & 0x7ff8) << 1;
}
#pragma pop

#pragma push
#pragma thumb on

void MICi_SetIrqFunction(u32 mask, void *handler)
{
    int i;

    for (i = 0; i < 25; i++) {
        if (mask & 1) {
            G_038048e0[i] = (OSIrqFunction)handler;
        }
        mask >>= 1;
    }
}
#pragma pop

#pragma push
#pragma thumb on

extern struct { int next; void *next2; int mask; void *handler; } G_0380701c;
extern void FUN_03803d78(void);

#define IRQ_HANDLER (*(void **)0x0380fffc)

void MIC_EnableMultipleInterrupt(void)
{
    u32 state;
    void *old = IRQ_HANDLER;

    if (old != FUN_03803d78) {
        G_0380701c.next = 0;
        G_0380701c.next2 = (void *)0x0380fe80;
        G_0380701c.mask = 0x40;
        G_0380701c.handler = old;
        state = FUN_022c6f28();
        IRQ_HANDLER = FUN_03803d78;
        FUN_022c6f34(state);
    }
}
#pragma pop

#pragma push
#pragma thumb on

void MIC_DisableMultipleInterrupt(void)
{
    u32 state;

    if (IRQ_HANDLER == FUN_03803d78) {
        state = FUN_022c6f28();
        IRQ_HANDLER = G_0380701c.handler;
        FUN_022c6f34(state);
    }
}
#pragma pop

#pragma push
#pragma thumb off

extern u32 G_03804608;

// HAND-ASM PRIMITIVE: the IRQ handler copied into work RAM.
asm void MIC_IrqHandler(void)
{
        mov     ip, #0x4000000
        add     r1, ip, #0x208
        ldrh    r0, [r1]
        tst     r0, r0
        bxeq    lr
        ldr     r3, [ip, #0x210]
        ldr     r1, [ip, #0x214]
        ands    r2, r1, r3
        bxeq    lr
        ldr     r0, =0x1df3fff
        tst     r2, r0
        streq   r2, [ip, #0x214]
        bxeq    lr
        stmdb   sp!, {lr}
        mrs     r0, spsr
        stmdb   sp!, {r0}
        stmdb   sp, {sp, lr} ^
        sub     sp, sp, #8
        mov     r0, #0x9f
        msr     cpsr_c, r0
        ldr     r1, =G_03804f84
        ldrh    r0, [r1, #2]
        add     r0, r0, #1
        strh    r0, [r1, #2]
        ldr     r1, =G_0380701c
        cmp     r0, #1
        moveq   r0, sp
        ldreq   sp, [r1, #4]
        streq   r0, [r1, #4]
        stmdb   sp!, {r3}
        ldr     r1, =G_03804608
        ldr     r0, [r1]
        tst     r0, r2
        strne   r0, [ip, #0x214]
        ldrne   r0, [r1, #4]
        ldrne   r3, =G_038048e0
        ldrne   r0, [r3, r0, lsl #2]
        bne     @Ldc
        mov     r3, #1
@L9c:
        ldr     r0, [r1, r3, lsl #3]
        tst     r0, r2
        addeq   r3, r3, #1
        beq     @L9c
        str     r0, [ip, #0x214]
        add     r0, r1, r3, lsl #3
        ldr     r2, [r0, #4]
        ldr     r3, =G_038048e0
        ldr     r0, [r3, r2, lsl #2]
        ldr     r2, =G_03804f84
        ldrh    r3, [r2, #2]
        cmp     r3, #1
        ldreq   r2, [r1]
        streq   r2, [ip, #0x210]
        moveq   r2, #0x1f
        msreq   cpsr_c, r2
@Ldc:
        ldr     r1, [ip, #0x210]
        stmdb   sp!, {r1}
        add     lr, pc, #0
        bx      r0
        mov     r0, #0x9f
        msr     cpsr_c, r0
        mov     ip, #0x4000000
        ldmia   sp!, {r0}
        ldr     r1, [ip, #0x210]
        eor     r2, r0, r1
        and     r1, r2, r1
        and     r0, r2, r0
        ldmia   sp!, {r3}
        orr     r3, r3, r1
        bic     r3, r3, r0
        str     r3, [ip, #0x210]
        ldr     r2, =G_03804f84
        ldr     r3, =G_0380701c
        ldrh    r0, [r2, #2]
        subs    r1, r0, #1
        strh    r1, [r2, #2]
        moveq   r0, sp
        ldreq   sp, [r3, #4]
        streq   r0, [r3, #4]
        mov     r0, #0x92
        msr     cpsr_c, r0
        ldmia   sp, {sp, lr} ^
        mov     r0, r0
        add     sp, sp, #8
        ldmia   sp!, {r0}
        msr     spsr_fc, r0
        tst     r1, r1
        ldreq   r0, =FUN_037fbf20
        addeq   lr, pc, #0
        bxeq    r0
        ldmia   sp!, {pc}
}
#pragma pop
