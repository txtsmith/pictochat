// flags: -O4,p -noThumb
#include "include/wl_work_arm7.h"

void WlTx_StepTestSignal(void)
{
    if ((*(u16 *)((u8 *)WL_WORK + 0x35c)) != 0) {
        (*(s16 *)0x04804000) = 0;
        (*(s16 *)0x04804004) = 0;
        (*(s16 *)0x048080a0) = ((*(volatile u16 *)0x048080a0)) | 0x8000;
        return;
    }
    (*(s16 *)0x048080ac) = 1;
    (*(s16 *)0x04808004) = 0;
    (*(s16 *)0x04808012) = 2;
    (*(u16 *)0x04808010) = 0xffff;
    (*(s16 *)0x04808194) = 0;
    (*(s16 *)0x04808040) = 0;
}
