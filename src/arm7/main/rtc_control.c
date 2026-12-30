// flags: -O4,s
#include "include/nds/types.h"
#include "include/rtc_sp_arm7.h"

// RTC access: the request thread, its PXI callback and the register reads and
// writes. The transfers go out as FUN_022cd6b0 / FUN_022cd6bc(6, register) /
// FUN_022cd6c8(buffer, length) / FUN_022cd6d4, with FUN_022cd194 opening the bus.
extern void FUN_022cd194(int mask);
extern void FUN_022cd6b0(void);
extern void FUN_022cd6bc(int cmd, int offset);
extern void FUN_022cd6c8(void *buf, int len);
extern void FUN_022cd6d4(void);
typedef struct RtcStatus1 { u16 reset : 1; u16 hour24 : 1; u16 rest : 14; } RtcStatus1;
extern struct { u8 unk_00[0x58]; BOOL busy; } G_02316b30;
extern struct { u8 unk_00[0x1c]; u16 command; } G_02316b70;
extern u8 G_023169b4[];

int RTCi_IsValidCommand(int a0)
{
    switch (a0) {
    case 0:
    case 1:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 35:
    case 36:
    case 37:
    case 38:
    case 39:
    case 40:
    case 41:
        return 1;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 33:
    case 34:
        break;
    }
    return 0;
}

#pragma push
#pragma thumb on
#pragma dont_inline on

extern int FUN_022cd2a8(void *queue, void *msg, int flags);

// PXI callback: checks the command and hands it to the request thread.
void RTCi_PxiCallback(int tag, u32 data, int err)
{
    u16 command;

    if (err) {
        return;
    }
    command = (data & 0x7f00) >> 8;
    if (RTCi_IsValidCommand(command) == TRUE) {
        if (G_02316b30.busy) {
            RTCi_ReturnResult(command, 3);
            return;
        }
        G_02316b30.busy = TRUE;
        G_02316b70.command = command;
        if (!FUN_022cd2a8(G_023169b4, NULL, 0)) {
            RTCi_ReturnResult(command, 4);
        }
    } else {
        RTCi_ReturnResult(command, 1);
    }
}
#pragma pop

extern int FUN_022cd2e8(int, int, int);

void RTCi_ReturnResult(int a0, int a1)
{
    while ((FUN_022cd2e8(5, (((a0 << 8) & 0x7f00) | 0x8000) | ((u8)a1), 0)) < 0) {
    }
}

#pragma push
#pragma thumb on
#pragma dont_inline on

extern void FUN_022cd5b8(void *queue, void *msg, int flags);


#define DONE(cmd, result) G_02316b30.busy = FALSE; RTCi_ReturnResult(cmd, result)

void RTCi_TaskThread(void)
{
    void *msg;
    u16 *shared = (u16 *)0x02fffde8;

    for (;;) {
        FUN_022cd5b8(G_023169b4, &msg, 1);
        switch (G_02316b70.command) {
        case 0:
            RTCi_Reset();
            DONE(0, 0);
            break;
        case 1:
            RTCi_SetHourFormat(((RtcStatus1 *)shared)->hour24);
            DONE(1, 0);
            break;
        case 0x10:
            RTCi_ReadDateTime(shared);
            DONE(0x10, 0);
            break;
        case 0x11:
            RTCi_ReadDate(shared);
            DONE(0x11, 0);
            break;
        case 0x12:
            RTCi_ReadTime(shared + 2);
            DONE(0x12, 0);
            break;
        case 0x13:
            if (!RTCi_ReadPulse(shared + 2)) {
                DONE(0x13, 2);
                break;
            }
            DONE(0x13, 0);
            break;
        case 0x14:
            if (!RTCi_ReadAlarm1(shared + 2)) {
                DONE(0x14, 2);
                break;
            }
            DONE(0x14, 0);
            break;
        case 0x15:
            if (!RTCi_ReadAlarm2(shared + 2)) {
                DONE(0x15, 2);
                break;
            }
            DONE(0x15, 0);
            break;
        case 0x16:
            RTCi_ReadStatus1(shared);
            DONE(0x16, 0);
            break;
        case 0x17:
            RTCi_ReadStatus2(shared + 1);
            DONE(0x17, 0);
            break;
        case 0x18:
            RTCi_ReadAdjust(shared + 2);
            DONE(0x18, 0);
            break;
        case 0x19:
            RTCi_ReadFree(shared + 2);
            DONE(0x19, 0);
            break;
        case 0x20:
            RTCi_WriteDateTime(shared);
            DONE(0x20, 0);
            break;
        case 0x21:
            RTCi_ReadTime(shared + 2);
            RTCi_WriteDateTime(shared);
            DONE(0x21, 0);
            break;
        case 0x22:
            RTCi_WriteTime(shared + 2);
            DONE(0x22, 0);
            break;
        case 0x23:
            if (!RTCi_WritePulse(shared + 2)) {
                DONE(0x23, 2);
                break;
            }
            DONE(0x23, 0);
            break;
        case 0x24:
            if (!RTCi_WriteAlarm1(shared + 2)) {
                DONE(0x24, 2);
                break;
            }
            DONE(0x24, 0);
            break;
        case 0x25:
            if (!RTCi_WriteAlarm2(shared + 2)) {
                DONE(0x25, 2);
                break;
            }
            DONE(0x25, 0);
            break;
        case 0x26:
            RTCi_WriteStatus1(shared);
            DONE(0x26, 0);
            break;
        case 0x27:
            RTCi_WriteStatus2(shared + 1);
            DONE(0x27, 0);
            break;
        case 0x28:
            RTCi_WriteAdjust(shared + 2);
            DONE(0x28, 0);
            break;
        case 0x29:
            RTCi_WriteFree(shared + 2);
            DONE(0x29, 0);
            break;
        default:
            DONE(G_02316b70.command, 1);
            break;
        }
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

typedef struct RtcReg { u16 cmd : 4; u16 bit4 : 1; u16 bit5 : 1; u16 bit6 : 1; u16 rest : 9; } RtcReg;

void RTCi_AlarmIntr(void)
{
    RtcReg st[2];
    u32 fired;

    RTCi_ReadStatus1(&st[1]);
    if (st[1].bit4 || st[1].bit5) {
        RTCi_ReadStatus2(&st[0]);
        fired = 0;
        if (st[1].bit4) {
            fired |= 1;
            st[0].cmd = 0;
        }
        if (st[1].bit5) {
            fired |= 2;
            st[0].bit6 = 0;
        }
        RTCi_WriteStatus2(&st[0]);
        RTCi_ReturnResult(0x30, fired);
    }
}
#pragma pop

#pragma push
#pragma thumb on
#pragma dont_inline on

u32 RTCi_BcdToHex(u32 bcd)
{
    u32 value = 0;
    int i;
    int scale;

    for (i = 0; i < 8; i++) {
        if (((bcd >> (i * 4)) & 0xf) >= 10) {
            return 0;
        }
    }
    for (i = 0, scale = 1; i < 8; i++) {
        value += ((bcd >> (i * 4)) & 0xf) * scale;
        scale *= 10;
    }
    return value;
}
#pragma pop

#pragma push
// THUMB (size 0xce is not a multiple of 4).
#pragma thumb on

// Sets bit 1 of the PMIC/codec register at device 0x86 offset 0x00 to the low
// bit of the caller's request, and - only when that bit actually changes -
// re-programs the two 3-byte parameter blocks at offsets 0x10 and 0x50 through
// the "on" (RTCi_AlarmHourTo24) or "off" (RTCi_AlarmHourTo12) transform.
//
// Every write goes out as the fixed FUN_022cd6b0 / FUN_022cd6bc(6, offset) /
// FUN_022cd6c8(buf, len) / FUN_022cd6d4 sequence, with FUN_022cd194(0x8000)
// gating the bus first.  If the bit already has the requested value the
// function returns without touching anything.
//
// The `lsl #30 / lsr #31` read and `bic #2 / orr (v & 1) << 1` write of the
// status byte are a 1-bit bitfield at bit 1, not hand-written shifts.
// The trailing `reserved` halfword and the params-before-reg declaration order
// are what put reg at sp+0 and params at sp+4 (mwcc lays the two 8-byte frame
// slots out in reverse declaration order once Reg is 4 bytes wide).

typedef struct Reg {
    unsigned short unused0 : 1;
    unsigned short enable : 1;
    unsigned short rest : 14;
    unsigned short reserved;
} Reg;

#pragma push
#pragma thumb on
#pragma dont_inline on

void RTCi_Reset(void)
{
    RtcStatus1 st;

    FUN_022cd194(0x8000);
    st.reset = 1;
    FUN_022cd6b0();
    FUN_022cd6bc(6, 0);
    FUN_022cd6c8(&st, 1);
    FUN_022cd6d4();
}
#pragma pop


void RTCi_SetHourFormat(unsigned short mode)
{
    unsigned char params[3];
    Reg reg;

    mode &= 1;
    if (mode != 1) {
        return;
    }

    FUN_022cd194(0x8000);
    RTCi_Transfer(0x86, 0, &reg, 1);
    if (reg.enable == mode) {
        return;
    }

    reg.enable = mode;
    FUN_022cd194(0x8000);
    FUN_022cd6b0();
    FUN_022cd6bc(6, 0);
    FUN_022cd6c8(&reg, 1);
    FUN_022cd6d4();

    RTCi_Transfer(0x86, 0x10, params, 3);
    if (mode == 0) {
        RTCi_AlarmHourTo12((RTCAlarmWord *)params);
    } else {
        RTCi_AlarmHourTo24((RTCAlarmWord *)params);
    }
    FUN_022cd6b0();
    FUN_022cd6bc(6, 0x10);
    FUN_022cd6c8(params, 3);
    FUN_022cd6d4();

    RTCi_Transfer(0x86, 0x50, params, 3);
    if (mode == 0) {
        RTCi_AlarmHourTo12((RTCAlarmWord *)params);
    } else {
        RTCi_AlarmHourTo24((RTCAlarmWord *)params);
    }
    FUN_022cd6b0();
    FUN_022cd6bc(6, 0x50);
    FUN_022cd6c8(params, 3);
    FUN_022cd6d4();
}
#pragma pop

void RTCi_ReadDateTime(void *dateTime)
{
    FUN_022cd194(0x8000);
    RTCi_Transfer(0x86, 0x20, dateTime, 7);
}

void RTCi_WriteDateTime(void *dateTime)
{
    FUN_022cd194(0x8000);
    FUN_022cd6b0();
    FUN_022cd6bc(6, 0x20);
    FUN_022cd6c8(dateTime, 7);
    FUN_022cd6d4();
}

void RTCi_ReadDate(void *date)
{
    FUN_022cd194(0x8000);
    RTCi_Transfer(0x86, 0x20, date, 4);
}

void RTCi_ReadTime(void *time)
{
    FUN_022cd194(0x8000);
    RTCi_Transfer(0x86, 0x60, time, 3);
}
