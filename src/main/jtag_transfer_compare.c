#include "types.h"
#include "chips.h"

/* Result 1: the reply is not the expected one. */
s32 jtag_transfer_compare(u32 *reply, const u32 *send, const u32 *mask, u32 bits, u32 high, u32 middle,
                          u32 low, u32 length, const ChipPlace *place, const u32 *expected)
{
    s32 result;
    u32 i, count;

    jtag_transfer(reply, send, mask, bits, high, middle, low, length, place);
    result = 0;
    count = bits - jtag_bypass_bits;
    for (i = 0; i < count; i++) {
        u32 bit = i % 32;

        if ((reply[i / 32] >> bit & 1) != (expected[i / 32] >> bit & 1))
            result = 1;
    }
    return result;
}
