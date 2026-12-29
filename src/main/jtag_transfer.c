#include "types.h"
#include "chips.h"

void jtag_transfer(u32 *reply, const u32 *send, const u32 *mask, u32 bits,
                   u32 high, u32 middle, u32 low, u32 length, const ChipPlace *place)
{
    if (jtag_restart_needed == 1)
        jtag_restart();
    if (high == jtag_last_high && middle == jtag_last_middle && low == jtag_last_low
        && length == jtag_last_length && place->instruction == jtag_last_start) {
        jtag_shift_data(reply, send, mask, bits, 0, place->data);
        return;
    }
    jtag_shift_instruction(high, middle, low, length, place->instruction);
    jtag_shift_data(reply, send, mask, bits, 1, place->data);
    jtag_last_high = high;
    jtag_last_middle = middle;
    jtag_last_low = low;
    jtag_last_length = length;
    jtag_last_start = place->instruction;
}
