// flags: -O4,p
#include "include/rtc_sp_arm7.h"

#pragma push
// Turns the BCD hour of an alarm register from 12-hour into 24-hour form: with
// the PM flag set, 0..11 gain 12 (0x12, or 0x18 across the BCD carry). 12..23
// stay and set the flag. An invalid hour becomes 0.

#pragma thumb on

void RTCi_AlarmHourTo24(RTCAlarmWord *p) {
    switch (p->hour) {
    case 0x00: case 0x01: case 0x02: case 0x03:
    case 0x04: case 0x05: case 0x06: case 0x07:
    case 0x10: case 0x11:
        if (p->afternoon) p->hour = p->hour + 0x12;
        break;
    case 0x08: case 0x09:
        if (p->afternoon) p->hour = p->hour + 0x18;
        break;
    case 0x12: case 0x13: case 0x14: case 0x15:
    case 0x16: case 0x17: case 0x18: case 0x19:
    case 0x20: case 0x21: case 0x22: case 0x23:
        p->afternoon = 1;
        break;
    default:
        p->afternoon = 0;
        p->hour = 0;
        break;
    }
}
#pragma pop
