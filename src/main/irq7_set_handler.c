#include "system.h"

void irq7_set_handler(Handler *handler)
{
    if (handler == 0) {
        system_state.irq_mask &= ~IRQ_7;
        BOARD->irq_mask = HIGH_BYTE(system_state.irq_mask) & BOARD->irq_mask;
        BOARD->irq_mask;
        irq7_handler = irq_handler_empty;
    } else {
        irq7_handler = handler;
        system_state.irq_mask |= IRQ_7;
        BOARD->irq_mask = HIGH_BYTE(system_state.irq_mask);
        BOARD->irq_mask;
    }
}
