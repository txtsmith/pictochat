// flags: -O4,p
#include "include/logo.h"
#include "include/nitro/mi/memory.h"
#include "include/nitro/os/systemCall.h"

#pragma push
#pragma thumb on

#define LOGO_TILE_BYTES 0x340   // 26 4bpp tiles

// Expands the logo into buffer with its set pixels as palette index color,
// then copies the tiles to dst.
void Logo_Decode(const void *logo, void *dst, u32 color, void *buffer)
{
    u8 work[0x100];

    logoUnpackParam.destOffset = color - 1;
    Logo_Decompress(logo, buffer, work);
    MIi_CpuCopyFast(buffer, dst, LOGO_TILE_BYTES);
}
#pragma pop

// The argument registers go to the stack and the copies are made twice over:
// this one was written in assembly, like its neighbours.
#pragma push
#pragma thumb on

asm void Logo_Decompress(const void *logo, void *dst, void *work)
{
    push    {r0, r1, r2, r4, lr}
    ldr     r0, =logoHuffmanHeader
    mov     r1, r2
    mov     r4, r1
    mov     r2, #0x24
    bl      MIi_CpuCopy16
    ldr     r0, [sp]
    mov     r2, #0x24
    add     r1, r4, r2
    mov     r2, #LOGO_DATA_SIZE
    bl      MIi_CpuCopy16
    mov     r0, r4
    ldr     r1, [sp, #4]
    mov     r2, #1
    lsl     r2, r2, #8
    add     r2, r2, r1
    ldr     r3, =logoStreamCallbacks
    bl      SVC_UncompressHuffmanFromDevice
    ldr     r0, [sp, #4]
    ldr     r2, =0xd082
    str     r2, [r0]
    mov     r1, r4
    bl      Logo_UnfilterDiff16
    mov     r0, r4
    ldr     r1, [sp, #4]
    ldr     r2, =logoUnpackParam
    bl      SVC_UnpackBits
    pop     {r0, r1, r2, r4, pc}
}
#pragma pop

#pragma push
#pragma thumb on

// BIOS Diff16bitUnFilter.
asm void Logo_UnfilterDiff16(const void *srcp, void *destp)
{
    swi 0x18
    bx lr
}
#pragma pop

#pragma push
#pragma thumb on

u32 Logo_StreamReadWord(const u8 *devicep);

// The stream is plain memory, so its header is just the first word.
int Logo_StreamInit(const u8 *devicep, void *ramp, const void *paramp)
{
    if (paramp != 0)
        return Logo_StreamReadWord(devicep);
    return 0;
}
#pragma pop

#pragma push
#pragma thumb on

int Logo_StreamTerminate(const u8 *devicep)
{
    return 0;
}
#pragma pop

#pragma push
#pragma thumb on

u8 Logo_StreamReadByte(const u8 *devicep)
{
    return *devicep;
}
#pragma pop

#pragma push
#pragma thumb on

u32 Logo_StreamReadWord(const u8 *devicep)
{
    return *(const u32 *)devicep;
}
#pragma pop
