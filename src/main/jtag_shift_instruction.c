#include "types.h"
#include "chips.h"

/* All other chips get ones: the bypass instruction. */
void jtag_shift_instruction(u32 high, u32 middle, u32 low, u32 length, u32 start)
{
    s32 i;

    jtag_clock(0, 1);
    jtag_clock(0, 1);
    jtag_clock(0, 0);
    jtag_clock(0, 0);
    for (i = 0; i < jtag_instruction_bits; i++) {
        u8 last = i == jtag_instruction_bits - 1;
        u8 bit;

        if (i >= start && i < start + length) {
            if (i - start < 32)
                bit = low >> (i - start & 31) & 1;
            else if (i - start < 64)
                bit = middle >> (i - start & 31) & 1;
            else
                bit = high >> (i - start & 31) & 1;
        } else {
            bit = 1;
        }
        jtag_clock(bit, last);
    }
    jtag_clock(0, 1);
    jtag_clock(0, 1);
}
