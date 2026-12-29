#include "system.h"

void vblank_set_handler(Handler *handler)
{
    vblank_handler = handler;
    if (handler == 0) {
        vblank_handler = irq_handler_empty;
    }
}
