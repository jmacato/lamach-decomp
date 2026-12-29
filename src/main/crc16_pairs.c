#include "types.h"
#include "audit.h"

u16 crc16_pairs(const u8 *start, s32 count, s32 skip)
{
    const u8 *data = start;
    const u16 *crc = crc_table;
    u32 sum;

    skip += 2;
    sum = FIRST_SUM;
    while (count-- != 0) {
        sum = (sum ^ crc[sum >> 24] << 8 | data[0]) << 8;
        sum = (sum ^ crc[sum >> 24] << 8 | data[1]) << 8;
        data += skip;
    }
    sum ^= crc[sum >> 24] << 8;
    return sum >> 8;
}
