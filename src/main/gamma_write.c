#include "types.h"
#include "chips.h"
#include "gamma.h"

/* Instructions of the video chip. */
enum { GAMMA_COLOR = 15, GAMMA_ADDRESS = 16 };

extern u32 chip_write_mode(u32, const ChipPlace *);

void gamma_write(const u8 *red, const u8 *green, const u8 *blue)
{
    u32 reply[2];
    u32 send[2];
    u32 i;

    chip_write_mode(JUPITER_GAMMA, &chip_places[CHIP_JUPITER]);
    send[0] = 256;
    jtag_transfer(reply, send, jtag_mask_all, jtag_bypass_bits + 9,
                  0, 0, GAMMA_ADDRESS, INSTRUCTION_BITS, &chip_places[CHIP_JUPITER]);
    for (i = 0; i < 256; i++) {
        send[0] = blue[i] | green[i] << 8 | red[i] << 16;
        jtag_transfer(reply, send, jtag_mask_all, jtag_bypass_bits + 24,
                      0, 0, GAMMA_COLOR, INSTRUCTION_BITS, &chip_places[CHIP_JUPITER]);
    }
    chip_write_mode(JUPITER_RUN, &chip_places[CHIP_JUPITER]);
}
