// flags: -O4,s -noThumb
#include "include/wl_work_arm7.h"

#pragma opt_dead_assignments off
#pragma optimize_for_size reset

typedef struct WlRegTest { u16 offset; u16 mask; } WlRegTest;
extern const u16 G_0231661c[];
extern const WlRegTest G_0231668c[];

#define MAC_REG(o) (*(volatile u16 *)(0x04808000 + (o)))

void WlHw_TestMacRegs(void)
{
    u32 errors = 0;
    u16 value;
    u32 j;
    u32 i;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 27; j++) {
            MAC_REG(G_0231668c[j].offset) = G_0231661c[i] & G_0231668c[j].mask;
            if (MAC_REG(G_0231668c[j].offset) != (G_0231661c[i] & G_0231668c[j].mask)) {
                if (errors++ > 0x20) {
                    goto end;
                }
            }
        }
    }
    value = 0x1234;
    for (j = 0; j < 27; j++) {
        MAC_REG(G_0231668c[j].offset) = value & G_0231668c[j].mask;
        value += 0x1234;
    }
    value = 0x1234;
    for (j = 0; j < 27; j++) {
        if (MAC_REG(G_0231668c[j].offset) != (value & G_0231668c[j].mask)) {
            if (errors++ > 0x20) {
                goto end;
            }
        }
        value += 0x1234;
    }
    for (j = 0; j < 27; j++) {
        MAC_REG(G_0231668c[j].offset) = 0;
        if (MAC_REG(G_0231668c[j].offset) != 0) {
            if (errors++ > 0x20) {
                goto end;
            }
        }
    }
end:
    if (errors) {
        WL_WORK->cfg.errorFlags |= 1;
    }
}
