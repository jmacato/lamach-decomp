#include "types.h"
#include "chips.h"

/* After a reset the chips hold the identifier instruction. */
void jtag_restart(void)
{
    jtag_reset();
    jtag_restart_needed = 0;
    jtag_last_high = jtag_id_high;
    jtag_last_middle = jtag_id_middle;
    jtag_last_low = jtag_id_low;
    jtag_last_length = jtag_id_length;
    jtag_last_start = jtag_id_start;
}
