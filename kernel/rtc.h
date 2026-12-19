#ifndef BITLANG_RTC_H
#define BITLANG_RTC_H

#include "types.h"

struct rtc_time {
    uint16_t year;
    uint8_t  month;
    uint8_t  day;
    uint8_t  hour;
    uint8_t  minute;
    uint8_t  second;
};

/* Reads hardware CMOS RTC (UTC) and converts to IST (+05:30). */
void rtc_read_ist(struct rtc_time *out);

#endif /* BITLANG_RTC_H */
