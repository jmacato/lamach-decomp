#include "audit.h"
#include "system.h"

void bookkeeping_clear(void)
{
    interrupts_off();
    mem_copy(&audit_empty, &bookkeeping, sizeof(Audit));
    mem_copy(&histogram_empty, &play_length_histogram, sizeof(Histogram));
    clock_now.high = clock_now.low = 0;
    backup_save();
    interrupts_on();
}
