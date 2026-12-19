#ifndef OXPID_RTC_H
#define OXPID_RTC_H

#include <oxpid/types.h>

struct rtc_time {
    uint16_t year;
    uint8_t  month;
    uint8_t  day;
    uint8_t  hour;
    uint8_t  minute;
    uint8_t  second;
};

void rtc_read_utc(struct rtc_time *out);
void rtc_read_ist(struct rtc_time *out);

#endif /* OXPID_RTC_H */
