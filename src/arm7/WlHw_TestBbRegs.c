// flags: -O4,s
#include "include/wl_work_arm7.h"

#pragma thumb off

extern u32 WlHw_ReadBb(u32 v);
extern u32 WlHw_WriteBb(u32 cmd, u32 data);
extern const u16 G_02316622[], G_02316654[];

void WlHw_TestBbRegs(void)
{
    u16 r4;
    u32 i8;
    u16 v8;
    u32 j;
    u16 r2;
    u32 i6;
    const u16 *skip;
    u16 r8;
    u16 v9;
    u32 i9;
    u32 errors;
    u16 v7;
    u16 r9;
    u16 r6;
    errors = 0;
    if (WL_WORK->rf.rfType == 5) {
        skip = G_02316622;
    } else {
        skip = G_02316654;
    }
    for (i8 = 0; i8 < 0x69; i8++) {
        if (WlHw_WriteBb(i8, 0xff) == -1) {
            errors = 1;
            goto end;
        }
    }
    v8 = 0;
    for (i8 = 0, i9 = 0; i8 < 0x69; i8++) {
        if (i8 == skip[i9]) {
            i9++;
        } else {
            r2 = WlHw_ReadBb(i8);
            if (r2 != 0xff) {
                if (errors++ > 0x20) {
                    goto end;
                }
            }
        }
    }
    for (i8 = 0; i8 < 0x69; i8++) {
        WlHw_WriteBb(i8, 0);
    }
    for (i8 = 0, i9 = 0; i8 < 0x69; i8++) {
        if (i8 == skip[i9]) {
            i9++;
        } else {
            r4 = WlHw_ReadBb(i8);
            if (r4 != 0) {
                if (errors++ > 0x20) {
                    goto end;
                }
            }
        }
    }
    v8 = 0x55;
    for (i8 = 0; i8 < 0x69;) {
        WlHw_WriteBb(i8, v8);
        i8++;
        v8 = ~v8;
    }
    v7 = 0x55;
    for (i6 = 0, i9 = 0; i6 < 0x69;) {
        if (i6 == skip[i9]) {
            i9++;
        } else {
            r6 = WlHw_ReadBb(i6);
            if (r6 != v7) {
                if (errors++ > 0x20) {
                    goto end;
                }
            }
        }
        i6++;
        v7 = ~v7 & 0xff;
    }
    v7 = 0xff;
    for (i8 = 0; i8 < 0x69;) {
        WlHw_WriteBb(i8, v7);
        i8++;
        v7--;
    }
    v8 = 0xff;
    for (i8 = 0, i9 = 0; i8 < 0x69; i8++, v8--) {
        if (i8 == skip[i9]) {
            i9++;
        } else {
            r8 = WlHw_ReadBb(i8);
            if (r8 != v8) {
                if (errors++ > 0x20) {
                    goto end;
                }
            }
        }
    }
    for (i8 = 0, i9 = 0; i8 < 0x69; i8++) {
        if (i8 == skip[i9]) {
            i9++;
        } else {
            v9 = 1;
            for (j = 0; j < 9; j++) {
                WlHw_WriteBb(i8, v9);
                r9 = WlHw_ReadBb(i8);
                if (r9 != v9) {
                    if (errors++ > 0x20) {
                        goto end;
                    }
                }
                v9 = (v9 << 1) & 0xff;
            }
        }
    }
end:
    if (errors) {
        WL_WORK->cfg.errorFlags |= 8;
    }
}
