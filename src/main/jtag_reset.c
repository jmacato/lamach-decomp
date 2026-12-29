#include "types.h"
#include "chips.h"

void jtag_reset(void)
{
    jtag_clock(0, 1);
    jtag_clock(0, 1);
    jtag_clock(0, 1);
    jtag_clock(0, 1);
    jtag_clock(0, 1);
    jtag_clock(0, 1);
    jtag_clock(0, 0);
}
