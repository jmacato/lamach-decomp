#include "board.h"
#include "chips.h"
#include "dma.h"
#include "render.h"
#include "system.h"

#define GFX_CHIP_ID 0x16C311DB

extern u32 jtag_reply[4];
extern u32 jtag_send[4];
extern u32 jtag_send_mask[2];
extern u32 gfx_id;

void gfx_init(void)
{
    jtag_send_mask[1] = 0;
    jtag_send_mask[0] = 1;
    jtag_send[1] = 0;
    jtag_send[0] = 1;
    jtag_transfer(jtag_reply, jtag_send, jtag_send_mask, jtag_bypass_bits + 32,
                  0, 0, MODE_REGISTER, INSTRUCTION_BITS, &chip_places[CHIP_JUPITER]);
    vblank_wait();
    vblank_wait();
    vblank_wait();
    jtag_read_ids();
    vblank_wait();
    vblank_wait();
    vblank_wait();

    system_state.irq_mask &= ~IRQ_VBLANK;
    BOARD->irq_mask = HIGH_BYTE(system_state.irq_mask) & BOARD->irq_mask;
    BOARD->irq_mask;
    jtag_send[0] = JUPITER_RUN;
    jtag_transfer(jtag_reply, jtag_send, jtag_mask_all, jtag_bypass_bits + 32,
                  0, 0, MODE_REGISTER, INSTRUCTION_BITS, &chip_places[CHIP_JUPITER]);
    busy_wait_long();
    TILE_FRAME_END = byte_swap(FRAME_END);
    busy_wait_long();
    busy_wait_long();
    busy_wait_long();

    gfx_id = gfx_config_read(PCI_ID);
    if (gfx_id == GFX_CHIP_ID) {
        gfx_config_write(PCI_BASE, 0xFFFFFFFF, REGISTER_ACCESS);
        gfx_config_write(PCI_COMMAND, 0xFFFF0000, 0x42);
        TILE_IRQ_CLEAR = HIGH_BYTE(IRQ_3) | IRQ_VBLANK | IRQ_2;
        system_state.irq_mask |= IRQ_0 | IRQ_VBLANK | IRQ_2 | IRQ_3;
        BOARD->irq_mask = HIGH_BYTE(system_state.irq_mask);
        BOARD->irq_mask;
        vblank_wait();
        vblank_wait();
        vblank_wait();
        board_state.graphics = 1;
    }

    jtag_send[0] = MERCURY_WRITE;
    jtag_transfer(jtag_reply, jtag_send, jtag_mask_all, jtag_bypass_bits + 32,
                  0, 0, MODE_REGISTER, INSTRUCTION_BITS, &chip_places[CHIP_MERCURY]);
    vblank_wait();
    vblank_wait();
    vblank_wait();
    jtag_send[0] = 0;
    jtag_transfer(jtag_reply, jtag_send, jtag_mask_all, jtag_bypass_bits + 32,
                  0, 0, MODE_REGISTER, INSTRUCTION_BITS, &chip_places[CHIP_VENUS]);
    jtag_send[0] = 1;
    jtag_transfer(jtag_reply, jtag_send, jtag_mask_all, jtag_bypass_bits + 32,
                  0, 0, MODE_REGISTER, INSTRUCTION_BITS, &chip_places[CHIP_EARTH_1]);
    jtag_transfer(jtag_reply, jtag_send, jtag_mask_all, jtag_bypass_bits + 32,
                  0, 0, MODE_REGISTER, INSTRUCTION_BITS, &chip_places[CHIP_EARTH_2]);
    jtag_send[0] = 1;
    jtag_transfer(jtag_reply, jtag_send, jtag_mask_all, jtag_bypass_bits + 32,
                  0, 0, MODE_REGISTER, INSTRUCTION_BITS, &chip_places[CHIP_MARS_1]);
    jtag_transfer(jtag_reply, jtag_send, jtag_mask_all, jtag_bypass_bits + 32,
                  0, 0, MODE_REGISTER, INSTRUCTION_BITS, &chip_places[CHIP_MARS_2]);
    jtag_transfer(jtag_reply, jtag_send, jtag_mask_all, jtag_bypass_bits + 32,
                  0, 0, MODE_REGISTER, INSTRUCTION_BITS, &chip_places[CHIP_MARS_3]);
    jtag_transfer(jtag_reply, jtag_send, jtag_mask_all, jtag_bypass_bits + 32,
                  0, 0, MODE_REGISTER, INSTRUCTION_BITS, &chip_places[CHIP_MARS_4]);
    vblank_wait();
    vblank_wait();
    jtag_send[0] = JUPITER_RUN;
    jtag_transfer(jtag_reply, jtag_send, jtag_mask_all, jtag_bypass_bits + 32,
                  0, 0, MODE_REGISTER, INSTRUCTION_BITS, &chip_places[CHIP_JUPITER]);
    vblank_wait();
    vblank_wait();
}
