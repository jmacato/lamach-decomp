#include "types.h"
#include "chips.h"

/* Bits that are not in the mask go back into the chain without a change. */
void jtag_shift_data(u32 *reply, const u32 *send, const u32 *mask, u32 end, u8 selected, u32 start)
{
    u8 bit;
    u32 i;
    u32 use, data;
    s32 chosen, last;

    if (!selected)
        jtag_clock(0, 1);
    jtag_clock(0, 0);
    jtag_clock(0, 0);

    bit = 0;
    for (i = 0; i < start; i++)
        bit = jtag_clock(bit, 0);

    bit = jtag_clock(0, 0);
    for (i = 0; i < end - start; i++) {
        if (i & 31)
            reply[i / 32] |= bit << (i & 31);
        else
            reply[i / 32] = bit;
        use = mask[i / 32] >> (i & 31);
        data = (send[i / 32] >> (i & 31)) & 1;
        last = i == end - start - 1;
        chosen = use & 1 ? -1 : 0;
        bit = jtag_clock((data & chosen) | (bit & ~chosen), last);
    }

    jtag_clock(0, 1);
    jtag_clock(0, 0);
}
