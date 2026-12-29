#include "types.h"
#include "audit.h"

#define NEXT(sum, byte) sum = ((sum ^ crc[sum >> 24] << 8) | ((byte) & 0xFF)) << 8
#define LAST(sum) sum ^= crc[sum >> 24] << 8

void crc16_bank(const u32 *data, s32 count, s32 skip, u16 *sums)
{
    u32 a, b, c, d, word;
    const u16 *crc = crc_table;

    skip++;
    a = b = c = d = FIRST_SUM;
    while (count--) {
        word = data[0];
        NEXT(a, word >> 24);
        NEXT(a, word >> 16);
        NEXT(b, word >> 8);
        NEXT(b, word);
        word = data[1];
        NEXT(c, word >> 24);
        NEXT(c, word >> 16);
        NEXT(d, word >> 8);
        NEXT(d, word);
        data += skip;
    }
    LAST(a);
    LAST(b);
    LAST(c);
    LAST(d);
    sums[0] = a >> 8;
    sums[1] = b >> 8;
    sums[2] = c >> 8;
    sums[3] = d >> 8;
}
