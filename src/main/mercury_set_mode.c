#include "types.h"
#include "chips.h"

void mercury_set_mode(s32 command)
{
    u32 reply[84];
    u32 send[84];

    if (command < 0) {
        send[0] = 0;
        jtag_transfer(reply, send, jtag_mask_all, jtag_bypass_bits + 25,
                      0, 0, CLEAR_REGISTER, INSTRUCTION_BITS, &chip_places[CHIP_MERCURY]);
        return;
    }
    if (command > 0)
        send[0] = MERCURY_WRITE;
    else
        send[0] = MERCURY_DRAW;
    jtag_transfer(reply, send, jtag_mask_all, jtag_bypass_bits + 32,
                  0, 0, MODE_REGISTER, INSTRUCTION_BITS, &chip_places[CHIP_MERCURY]);
}
