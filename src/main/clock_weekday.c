#include "types.h"
#include "eeprom.h"

#define TENS(digits) ((digits) >> 4)
#define ONES(digits) ((digits) & 15)

s32 clock_weekday(const Clock *clock)
{
    s32 year, month, day;

    year = TENS(clock->century) * 1000 + ONES(clock->century) * 100
        + TENS(clock->year) * 10 + ONES(clock->year);
    month = TENS(clock->month) + ONES(clock->month);
    day = TENS(clock->day) * 10 + ONES(clock->day);
    if (month <= 2) {
        year--;
        month += 12;
    }
    return (year + year / 4 - year / 100 + year / 400 + (month * 13 + 8) / 5 + day) % 7;
}
