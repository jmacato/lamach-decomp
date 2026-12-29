#include "types.h"
#include "chips.h"
#include "render.h"

/* Returns the old mode. */
u32 chip_write_mode(u32 mode, const ChipPlace *chip)
{
    u32 reply[2];
    u32 send[2];

    send[0] = mode;
    jtag_transfer(reply, send, jtag_mask_all, jtag_bypass_bits + 32,
                  0, 0, MODE_REGISTER, INSTRUCTION_BITS, chip);
    frame_wait();
    frame_wait();
    return reply[0];
}
