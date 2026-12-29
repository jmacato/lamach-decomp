#include "system.h"

extern volatile s32 irq2_time;
extern s32 irq2_to_vblank_time;

void irq2_time_measure(void)
{
    volatile s32 now;

    now = time_base();
    if (irq2_time != 0) {
        irq2_to_vblank_time = now - irq2_time;
    } else {
        irq2_to_vblank_time = 0;
    }
    irq2_time = 0;
}
