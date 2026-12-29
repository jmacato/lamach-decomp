#include "system.h"

void handlers_reset(void)
{
    irq0_handler = vblank_handler = network_handler = wait_handler = flip_handler
        = irq5_handler = irq7_handler = test_handler = irq_handler_empty;
}
