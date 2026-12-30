// flags: -O4,s
#include "include/rtc_sp_arm7.h"

#pragma push
// size: 0xb8, not funcs.json's 0x68 - the cached bound stops inside the Thumb
// halfword jump table (36 entries at 0x022cdb5a) and misses the three case
// bodies plus the two trailing pool words.

// Turns the BCD hour of an alarm register from 24-hour into 12-hour form:
// 0..11 stay, 12..23 lose 12 (0x12, or 0x18 across the BCD carry) and set the
// PM flag. An invalid hour becomes 0.

#pragma thumb on

void RTCi_AlarmHourTo12(RTCAlarmWord *p)
{
    switch (p->hour) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 16:
    case 17:
        p->afternoon = 0;
        break;
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
    case 34:
    case 35:
        p->afternoon = 1;
        p->hour = p->hour - 0x12;
        break;
    case 32:
    case 33:
        p->afternoon = 1;
        p->hour = p->hour - 0x18;
        break;
    default:
        p->afternoon = 0;
        p->hour = 0;
        break;
    }
}
#pragma pop
