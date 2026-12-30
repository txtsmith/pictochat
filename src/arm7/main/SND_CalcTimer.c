// flags: -O4,s
#include "include/nitro/os/systemCall.h"
#include "include/snd_sp_arm7.h"

#pragma push
#pragma thumb on

u16 SND_CalcTimer(int timer, int pitch)
{
    u64 result;
    int octave = 0;
    int offset = -pitch;

    while (offset < 0) {
        octave--;
        offset += 0x300;
    }
    while (offset >= 0x300) {
        octave++;
        offset -= 0x300;
    }
    result = SVC_GetPitchTable(offset);
    result += 0x10000;
    result *= timer;
    if (octave - 16 <= 0) {
        result >>= -(octave - 16);
    } else if (octave - 16 < 32) {
        if (result & (0xffffffffffffffffULL << (32 - (octave - 16)))) {
            return 0xffff;
        }
        result <<= octave - 16;
    } else {
        return 0xffff;
    }
    if (result < 0x10) {
        result = 0x10;
    } else if (result > 0xffff) {
        result = 0xffff;
    }
    return (u16)result;
}
#pragma pop
