#include "system.h"

extern s32 irq3_to_flip_time;
extern volatile s32 irq3_time;

void irq3_time_measure(void)
{
    s32 now = time_base();

    if (irq3_time) {
        irq3_to_flip_time = now - irq3_time;
    } else {
        irq3_to_flip_time = 0;
    }
    irq3_time = 0;
}
