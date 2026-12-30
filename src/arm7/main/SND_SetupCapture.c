// flags: -O4,s
#include "include/nds/types.h"
#include "include/snd_sp_arm7.h"

#pragma push
#pragma thumb on

#define REG_SNDCAPxCNT(cap) (*(vu8 *)(0x04000508 + (cap)))
#define REG_SNDCAPDAD_BASE 0x04000510
#define REG_SNDCAPLEN_BASE 0x04000514

// Enumerators, not plain 0 and 1: the compiler orders the two arms by them.
typedef enum { SND_CAPTURE_REPEAT, SND_CAPTURE_ONESHOT } SNDCaptureLoop;

// SND_SetupCapture: points a capture unit at its buffer; it does not start it.
void SND_SetupCapture(int capture, int format, void *buffer, int length, BOOL loop, int in, int out)
{
    int offset;

    offset = capture * 8;
    REG_SNDCAPxCNT(capture) = (format << 3) | ((loop ? SND_CAPTURE_REPEAT : SND_CAPTURE_ONESHOT) << 2) | (in << 1) | out;
    *(void *volatile *)(REG_SNDCAPDAD_BASE + offset) = buffer;
    *(vu16 *)(REG_SNDCAPLEN_BASE + offset) = length;
}
#pragma pop
