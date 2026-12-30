// flags: -O4,s
#include "include/nds/types.h"
#include "include/rtc_sp_arm7.h"

#pragma push
#pragma thumb on
#pragma dont_inline on

typedef struct RtcReg { u16 cmd : 4; u16 bit4 : 1; u16 bit5 : 1; u16 bit6 : 1; u16 rest : 9; } RtcReg;
extern void FUN_022cd194(int);
extern void FUN_022cd6b0(void);
extern void FUN_022cd6bc(int cmd, int offset);
extern void FUN_022cd6c8(void *buf, int len);
extern void FUN_022cd6d4(void);

BOOL RTCi_WriteAlarm1(void *data)
{
    RtcReg st;

    FUN_022cd194(0x8000);
    RTCi_Transfer(0x86, 0x40, &st, 1);
    if (st.cmd == 4) {
        FUN_022cd6b0();
        FUN_022cd6bc(6, 0x10);
        FUN_022cd6c8(data, 3);
        FUN_022cd6d4();
        return TRUE;
    }
    return FALSE;
}
#pragma pop
