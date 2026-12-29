#include "network_board.h"

/* An exception shows its number on the LEDs. */
#define EXCEPTION(name, number) \
    void name(void) \
    { \
        LOW_BYTE(d0) = number; \
        JUMP(error_show); \
    }

EXCEPTION(bus_error, 1)
EXCEPTION(address_error, 2)
EXCEPTION(illegal_instruction, 3)
EXCEPTION(zero_divide, 4)
EXCEPTION(check_exception, 5)
EXCEPTION(overflow_exception, 6)
EXCEPTION(privilege_violation, 7)
EXCEPTION(trace_exception, 8)
EXCEPTION(line_a_exception, 9)
EXCEPTION(line_f_exception, 10)

void unknown_interrupt(void)
{
    LOW_BYTE(d0) = 0xFF;
    FALL_INTO(error_show);
}

/* A LED is on for a bit that is 0. */
void error_show(void)
{
    register s16 wait D1;

    d0b = ~d0b;
    for (;;) {
        leds = d0b;
        wait = 0x8000;
        do {
            NOP;
        } while (--wait != -1);
        leds = 0xFF;
        wait = 0x8000;
        do {
            NOP;
        } while (--wait != -1);
    }
}
