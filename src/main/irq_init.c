#include "system.h"
#include "pad.h"
#include "sound.h"

void irq_init(s32 interval)
{
    irq0_handler = vblank_handler = network_handler = wait_handler = flip_handler
        = irq5_handler = irq7_handler = test_handler = irq_handler_empty;
    system_state.frames_left = interval;
    system_state.interval = interval;
    system_state.transfer_count = 0;
    system_state.irq_mask = 0;
    sound_port_init();

    TILE_IRQ_CLEAR = HIGH_BYTE(IRQ_3) | IRQ_0 | IRQ_VBLANK | IRQ_2;
    system_state.irq_mask = IRQ_SOUND | IRQ_5 | IRQ_VBLANK;
    BOARD->irq_mask = HIGH_BYTE(system_state.irq_mask);
    BOARD->irq_mask;
    inputs_read();
}
