#include "types.h"
#include "special.h"
#include "system.h"

extern u32 irq3_time;
extern u32 irq3_count;

void irq3_run(void)
{
    irq3_time = time_base();
    irq3_count++;
}
