// flags: -O4,s
#include "include/nds/types.h"
#include "include/rtc_sp_arm7.h"

#pragma push
#pragma thumb on
#pragma dont_inline on

typedef struct RtcReg { u16 cmd : 4; u16 bit4 : 1; u16 bit5 : 1; u16 bit6 : 1; u16 rest : 9; } RtcReg;
extern void FUN_022cd194(int);

BOOL RTCi_ReadAlarm2(void *data)
{
    RtcReg st;

    FUN_022cd194(0x8000);
    RTCi_Transfer(0x86, 0x40, &st, 1);
    if (st.bit6) {
        RTCi_Transfer(0x86, 0x50, data, 3);
        return TRUE;
    }
    return FALSE;
}
#pragma pop
