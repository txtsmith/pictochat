// flags: -O4,p -noThumb
#include "include/nds/types.h"

extern void FUN_02335718(void);

asm void _dadd(void)
{
        stmdb   sp!, {r4, lr}
        eors    ip, r1, r3
        eormi   r3, r3, #0x80000000
        bmi     FUN_02335718
        subs    ip, r0, r2
        sbcs    lr, r1, r3
        bhs     @L2c
        adds    r2, r2, ip
        adc     r3, r3, lr
        subs    r0, r0, ip
        sbc     r1, r1, lr
@L2c:
        mov     lr, #0x80000000
        mov     ip, r1, lsr #0x14
        orr     r1, lr, r1, lsl #11
        orr     r1, r1, r0, lsr #21
        mov     r0, r0, lsl #0xb
        movs    r4, ip, lsl #0x15
        cmnne   r4, #0x200000
        beq     @L128
        mov     r4, r3, lsr #0x14
        orr     r3, lr, r3, lsl #11
        orr     r3, r3, r2, lsr #21
        mov     r2, r2, lsl #0xb
        movs    lr, r4, lsl #0x15
        beq     @L170
@L64:
        subs    r4, ip, r4
        beq     @Lbc
        cmp     r4, #0x20
        ble     @La0
        cmp     r4, #0x38
        movge   r4, #0x3f
        sub     r4, r4, #0x20
        rsb     lr, r4, #0x20
        orrs    lr, r2, r3, lsl lr
        mov     r2, r3, lsr r4
        orrne   r2, r2, #1
        adds    r0, r0, r2
        adcs    r1, r1, #0
        blo     @Le4
        b       @Lc8
@La0:
        rsb     lr, r4, #0x20
        movs    lr, r2, lsl lr
        rsb     lr, r4, #0x20
        mov     r2, r2, lsr r4
        orr     r2, r2, r3, lsl lr
        mov     r3, r3, lsr r4
        orrne   r2, r2, #1
@Lbc:
        adds    r0, r0, r2
        adcs    r1, r1, r3
        blo     @Le4
@Lc8:
        add     ip, ip, #1
        and     r4, r0, #1
        movs    r1, r1, rrx
        orr     r0, r4, r0, rrx
        mov     lr, ip, lsl #0x15
        cmn     lr, #0x200000
        beq     @L2f4
@Le4:
        movs    r2, r0, lsl #0x15
        mov     r0, r0, lsr #0xb
        orr     r0, r0, r1, lsl #21
        add     r1, r1, r1
        mov     r1, r1, lsr #0xc
        orr     r1, r1, ip, lsl #20
        tst     r2, #0x80000000
        ldmeqia sp!, {r4, lr}
        bxeq    lr
        movs    r2, r2, lsl #1
        andeqs  r2, r0, #1
        ldmeqia sp!, {r4, lr}
        bxeq    lr
        adds    r0, r0, #1
        adc     r1, r1, #0
        ldmia   sp!, {r4, lr}
        bx      lr
@L128:
        cmp     ip, #0x800
        movge   lr, #0x80000000
        movlt   lr, #0
        bics    ip, ip, #0x800
        beq     @L194
        orrs    r4, r0, r1, lsl #1
        bne     @L2d0
        mov     r4, r3, lsr #0x14
        mov     r3, r3, lsl #0xb
        orr     r3, r3, r2, lsr #21
        mov     r2, r2, lsl #0xb
        movs    r4, r4, lsl #0x15
        beq     @L2bc
        cmn     r4, #0x200000
        bne     @L2bc
        orrs    r4, r2, r3, lsl #1
        beq     @L2bc
        b       @L2d0
@L170:
        cmp     r4, #0x800
        movge   lr, #0x80000000
        movlt   lr, #0
        bic     ip, ip, #0x800
        bics    r4, r4, #0x800
        beq     @L200
        orrs    r4, r2, r3, lsl #1
        bne     @L2d0
        b       @L2bc
@L194:
        orrs    r4, r0, r1, lsl #1
        beq     @L1d4
        mov     ip, #1
        bic     r1, r1, #0x80000000
        mov     r4, r3, lsr #0x14
        mov     r3, r3, lsl #0xb
        orr     r3, r3, r2, lsr #21
        mov     r2, r2, lsl #0xb
        movs    r4, r4, lsl #0x15
        cmnne   r4, #0x200000
        mov     r4, r4, lsr #0x15
        orr     r4, r4, lr, lsr #20
        beq     @L170
        orr     r3, r3, #0x80000000
        orr     ip, ip, lr, lsr #20
        b       @L64
@L1d4:
        mov     ip, r3, lsr #0x14
        mov     r1, r3, lsl #0xb
        orr     r1, r1, r2, lsr #21
        mov     r0, r2, lsl #0xb
        movs    r4, ip, lsl #0x15
        beq     @L288
        cmn     r4, #0x200000
        bne     @L288
        orrs    r4, r0, r1, lsl #1
        beq     @L2bc
        b       @L2d4
@L200:
        orrs    r4, r2, r3, lsl #1
        beq     @L298
        mov     r4, #1
        bic     r3, r3, #0x80000000
        cmp     r1, #0
        bpl     @L224
        orr     ip, ip, lr, lsr #20
        orr     r4, r4, lr, lsr #20
        b       @L64
@L224:
        adds    r0, r0, r2
        adcs    r1, r1, r3
        blo     @L244
        add     ip, ip, #1
        and     r4, r0, #1
        movs    r1, r1, rrx
        mov     r0, r0, rrx
        orr     r0, r0, r4
@L244:
        cmp     r1, #0
        subges  ip, ip, #1
        movs    r2, r0, lsl #0x15
        mov     r0, r0, lsr #0xb
        orr     r0, r0, r1, lsl #21
        add     r1, r1, r1
        orr     r1, lr, r1, lsr #12
        orr     r1, r1, ip, lsl #20
        ldmeqia sp!, {r4, lr}
        bxeq    lr
        tst     r2, #0x80000000
        ldmeqia sp!, {r4, lr}
        bxeq    lr
        movs    r2, r2, lsl #1
        andeqs  r2, r0, #1
        ldmeqia sp!, {r4, lr}
        bxeq    lr
@L288:
        mov     r1, r3
        mov     r0, r2
        ldmia   sp!, {r4, lr}
        bx      lr
@L298:
        cmp     r1, #0
        subges  ip, ip, #1
        mov     r0, r0, lsr #0xb
        orr     r0, r0, r1, lsl #21
        add     r1, r1, r1
        orr     r1, lr, r1, lsr #12
        orr     r1, r1, ip, lsl #20
        ldmia   sp!, {r4, lr}
        bx      lr
@L2bc:
        ldr     r1, =0x7ff00000
        orr     r1, lr, r1
        mov     r0, #0
        ldmia   sp!, {r4, lr}
        bx      lr
@L2d0:
        mov     r1, r3
@L2d4:
        mvn     r0, #0
        bic     r1, r0, #0x80000000
        ldmia   sp!, {r4, lr}
        bx      lr
        mvn     r0, #0
        bic     r1, r0, #0x80000000
        ldmia   sp!, {r4, lr}
        bx      lr
@L2f4:
        cmp     ip, #0x800
        movge   lr, #0x80000000
        movlt   lr, #0
        ldr     r1, =0x7ff00000
        orr     r1, lr, r1
        mov     r0, #0
        ldmia   sp!, {r4, lr}
        bx      lr
}

asm void _ll_ufrom_d(void)
{
        tst     r1, #0x80000000
        bne     @L64
        ldr     r2, =0x43e
        subs    r2, r2, r1, lsr #20
        blt     @L7c
        cmp     r2, #0x40
        bge     @L58
        mov     ip, r1, lsl #0xb
        orr     ip, ip, #0x80000000
        orr     ip, ip, r0, lsr #21
        cmp     r2, #0x20
        ble     @L40
        sub     r2, r2, #0x20
        mov     r1, #0
        mov     r0, ip, lsr r2
        bx      lr
@L40:
        mov     r3, r0, lsl #0xb
        mov     r1, ip, lsr r2
        mov     r0, r3, lsr r2
        rsb     r2, r2, #0x20
        orr     r0, r0, ip, lsl r2
        bx      lr
@L58:
        mov     r1, #0
        mov     r0, #0
        bx      lr
@L64:
        cmn     r1, #0x100000
        cmpeq   r0, #0
        bhi     @L7c
        mov     r1, #0
        mov     r0, #0
        bx      lr
@L7c:
        mvn     r1, #0
        mvn     r0, #0
        bx      lr
}
