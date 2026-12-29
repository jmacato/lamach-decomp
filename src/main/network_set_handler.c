#include "system.h"

void network_set_handler(Handler *handler)
{
    if (handler == 0) {
        system_state.irq_mask &= ~IRQ_NETWORK;
        BOARD->irq_mask = HIGH_BYTE(system_state.irq_mask) & BOARD->irq_mask;
        BOARD->irq_mask;
        network_handler = irq_handler_empty;
    } else {
        network_handler = handler;
        TILE_IRQ_CLEAR = HIGH_BYTE(IRQ_NETWORK);
        system_state.irq_mask |= IRQ_NETWORK;
        BOARD->irq_mask = HIGH_BYTE(system_state.irq_mask);
        BOARD->irq_mask;
    }
}
