#include "types.h"
#include "audit.h"
#include "system.h"

#define BYTES 7

const Time time_digit_frames[] = {
    { 11571, 0xE2B38D80 },
    { 1157, 0x304527C0 },
    { 115, 0xB806EA60 },
    { 11, 0x92671770 },
    { 1, 0x283D8258 },
    { 0, 0x1D9FC03C },
    { 0, 0x2F66006 },
    { 0, 0x4BD667 },
    { 0, 0x1F9956 },
    { 0, 0x328EF },
    { 0, 34515 },
    { 0, 3452 },
    { 0, 576 },
    { 0, 58 },
};

void frames_to_time(Time frames, u8 *time)
{
    Time left = frames;
    const Time *unit;
    int digits;
    int i, j, order;

    time += BYTES + 1;
    unit = time_digit_frames - 1;
    i = BYTES;
    while (i-- > 0) {
        j = 2;
        while (j-- > 0) {
            digits <<= 4;
            unit++;
            order = time_compare(left, *unit);
            if (order >= 0) {
                Time digit = time_divide(left, *unit);

                digits |= digit.low;
                left = time_remainder(left, *unit);
            }
        }
        *--time = digits;
    }
}
