// flags: -O4,p
#include "include/clock.h"
#include "include/system_state.h"
#include "include/rtc.h"
#include "include/nitro/rtc/rtc.h"

#pragma push
#pragma thumb on
#pragma optimize_for_size on

extern RTCDate G_0238edd0;
extern RTCTime clockTime_0238edc4;

void Clock_Update(void)
{
    if (System_GetState()->frameCount % 20 == 0 && RTC_GetDateTime(&G_0238edd0, &clockTime_0238edc4)) {
        G_0238edc4.date.year = 0;
        G_0238edc4.date.month = 1;
        G_0238edc4.date.day = 1;
        G_0238edc4.date.week = 0;
        G_0238edc4.time.hour = 0;
        G_0238edc4.time.minute = 0;
        G_0238edc4.time.second = 0;
    }
}
#pragma pop

#pragma push
#pragma optimize_for_size on

void Clock_GetTime(RTCTime *out)
{
    Clock_Update();
    *out = G_0238edc4.time;
}
#pragma pop

#pragma push
#pragma optimize_for_size on

void Clock_GetDate(RTCDate *out)
{
    Clock_Update();
    *out = G_0238edc4.date;
}
#pragma pop
