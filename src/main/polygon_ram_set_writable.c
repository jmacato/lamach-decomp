#include "types.h"
#include "chips.h"
#include "render.h"

void polygon_ram_set_writable(s32 writable)
{
    u32 reply[84];
    u32 send[84];

    if (writable) {
        send[0] = MERCURY_WRITE;
        jtag_transfer(reply, send, jtag_mask_all, jtag_bypass_bits + 32,
                      0, 0, MODE_REGISTER, INSTRUCTION_BITS, &chip_places[CHIP_MERCURY]);
        return;
    }
    send[0] = MERCURY_DRAW;
    jtag_transfer(reply, send, jtag_mask_all, jtag_bypass_bits + 32,
                  0, 0, MODE_REGISTER, INSTRUCTION_BITS, &chip_places[CHIP_MERCURY]);
    frame_wait();
    frame_wait();
    frame_wait();
    frame_wait();
    frame_wait();
}
