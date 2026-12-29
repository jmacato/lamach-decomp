#include "system.h"

void irq0_set_handler(Handler *handler)
{
    if (handler == 0) {
        system_state.irq_mask &= ~IRQ_0;
        BOARD->irq_mask = HIGH_BYTE(system_state.irq_mask) & BOARD->irq_mask;
        BOARD->irq_mask;
        irq0_handler = irq_handler_empty;
    } else {
        irq0_handler = handler;
        TILE_IRQ_CLEAR = HIGH_BYTE(IRQ_0);
        system_state.irq_mask |= IRQ_0;
        BOARD->irq_mask = HIGH_BYTE(system_state.irq_mask);
        BOARD->irq_mask;
    }
}
