#include "system.h"

void flip_run(void)
{
    irq3_time_measure();
    flip_count = flip_count + 1;
}
