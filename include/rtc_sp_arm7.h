// The ARM7 side of the real-time clock library: register access over the RTC's
// serial interface and the thread that answers the ARM9's requests.
#ifndef RTC_SP_ARM7_H
#define RTC_SP_ARM7_H

#include "include/nds/types.h"

void RTC_Init(u32 prio);
u32 RTCi_BcdToHex(u32 bcd);
void RTCi_Transfer(int command, int reg, void *buf, int len);   // one register read (0x86) or write (6)
void RTCi_ReturnResult(int command, int result);
void RTCi_SetHourFormat(u16 mode);
void RTCi_Reset(void);

// An alarm register as the chip holds it. The hour is BCD, 12- or 24-hour
// depending on status 1.
typedef struct RTCAlarmWord {
    u32 week : 8;
    u32 hour : 6;
    u32 afternoon : 1;
    u32 rest : 17;
} RTCAlarmWord;

void RTCi_AlarmHourTo12(RTCAlarmWord *alarm);    // 24-hour BCD to 12-hour BCD and the PM flag
void RTCi_AlarmHourTo24(RTCAlarmWord *alarm);    // and back; an hour that is not valid becomes 0

void RTCi_ReadStatus1(void *data);
void RTCi_WriteStatus1(void *data);
void RTCi_ReadStatus2(void *data);
void RTCi_WriteStatus2(void *data);
void RTCi_ReadDateTime(void *dateTime);
void RTCi_WriteDateTime(void *dateTime);
void RTCi_ReadDate(void *date);
void RTCi_ReadTime(void *time);
void RTCi_WriteTime(void *time);
void RTCi_ReadAdjust(void *data);
void RTCi_WriteAdjust(void *data);
void RTCi_ReadFree(void *data);
void RTCi_WriteFree(void *data);

// These return FALSE when the interrupt mode in status 2 rules the register out.
BOOL RTCi_ReadPulse(void *data);
BOOL RTCi_WritePulse(void *data);
BOOL RTCi_ReadAlarm1(void *data);
BOOL RTCi_WriteAlarm1(void *data);
BOOL RTCi_ReadAlarm2(void *data);
BOOL RTCi_WriteAlarm2(void *data);

#endif
