#include "rtc.h"
#include "ports.h"

#define CMOS_ADDR 0x70
#define CMOS_DATA 0x71

static uint8_t cmos_read(uint8_t reg) {
    outb(CMOS_ADDR, reg);
    return inb(CMOS_DATA);
}

static bool rtc_updating(void) {
    return (cmos_read(0x0A) & 0x80) != 0;
}

static uint8_t bcd_to_bin(uint8_t val) {
    return (uint8_t)((val & 0x0F) + ((val >> 4) * 10));
}

static uint8_t days_in_month(uint16_t year, uint8_t month) {
    static const uint8_t days[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    uint8_t d;
    if (month < 1 || month > 12) {
        return 30;
    }
    d = days[month - 1];
    if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))) {
        d = 29;
    }
    return d;
}

void rtc_read_ist(struct rtc_time *out) {
    uint8_t sec, min, hour, day, month, year, status_b;
    uint16_t full_year;

    while (rtc_updating()) {
        /* wait for update-in-progress flag to clear */
    }

    sec      = cmos_read(0x00);
    min      = cmos_read(0x02);
    hour     = cmos_read(0x04);
    day      = cmos_read(0x07);
    month    = cmos_read(0x08);
    year     = cmos_read(0x09);
    status_b = cmos_read(0x0B);

    if (!(status_b & 0x04)) {
        sec   = bcd_to_bin(sec);
        min   = bcd_to_bin(min);
        hour  = bcd_to_bin(hour & 0x7F);
        day   = bcd_to_bin(day);
        month = bcd_to_bin(month);
        year  = bcd_to_bin(year);
    }

    full_year = (uint16_t)(2000 + year);

    /* Convert UTC to IST (+05:30) */
    min += 30;
    if (min >= 60) {
        min -= 60;
        hour += 1;
    }
    hour += 5;
    if (hour >= 24) {
        hour -= 24;
        day += 1;
        if (day > days_in_month(full_year, month)) {
            day = 1;
            month += 1;
            if (month > 12) {
                month = 1;
                full_year += 1;
            }
        }
    }

    out->year   = full_year;
    out->month  = month;
    out->day    = day;
    out->hour   = hour;
    out->minute = min;
    out->second = sec;
}
