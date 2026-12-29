#include "types.h"
#include "chips.h"

/* Like jtag_transfer, but always sends the instruction. */
void jtag_transfer_full(u32 *reply, const u32 *send, const u32 *mask, u32 bits,
                        u32 high, u32 middle, u32 low, u32 length, const ChipPlace *place)
{
    s32 i;
    u32 start;

    if (jtag_restart_needed == 1)
        jtag_restart();
    start = place->instruction;
    jtag_clock(0, 1);
    jtag_clock(0, 1);
    jtag_clock(0, 0);
    jtag_clock(0, 0);
    for (i = 0; i < jtag_instruction_bits; i++) {
        s32 last = i == jtag_instruction_bits - 1;
        s32 bit;
        u32 word;

        if (i >= start && i < start + length) {
            if (i - start < 32)
                word = low;
            else
                word = i - start < 64 ? middle : high;
            bit = (word >> ((i - start) & 31)) & 1;
        } else {
            bit = 1;
        }
        jtag_clock(bit, last);
    }
    jtag_clock(0, 1);
    jtag_clock(0, 1);
    jtag_shift_data(reply, send, mask, bits, 1, place->data);
    jtag_last_high = high;
    jtag_last_middle = middle;
    jtag_last_low = low;
    jtag_last_length = length;
    jtag_last_start = place->instruction;
    jtag_clock(0, 0);
    jtag_clock(0, 0);
    jtag_clock(0, 0);
}
