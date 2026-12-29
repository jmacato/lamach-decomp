#include "types.h"
#include "chips.h"

void mercury_write_mode(u32 mode)
{
    u32 reply[84];
    u32 send[84];

    send[0] = mode;
    jtag_transfer(reply, send, jtag_mask_all, jtag_bypass_bits + 32,
                  0, 0, MODE_REGISTER, INSTRUCTION_BITS, &chip_places[CHIP_MERCURY]);
}
