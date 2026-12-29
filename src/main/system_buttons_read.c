#include "system.h"
#include "pad.h"

enum { SECOND_BANK = 0x1000000 };
enum { FIRST_PAIR = 0xC, SECOND_PAIR = 0x300 };

/* The test and service buttons exist two times. Bits 10 and 11 are set when one of the two is down. */
s32 system_buttons_read(Pad *pad)
{
    u16 buttons;
    u32 first;

    do {
        INPUTS->bank = SECOND_BANK;
    } while (!(INPUTS->bank & SECOND_BANK));
    buttons = INPUTS->system >> 22;
    do {
        INPUTS->bank = 0;
    } while (INPUTS->bank & SECOND_BANK);
    first = INPUTS->system >> 24;
    buttons = ~(first
        | ((first & FIRST_PAIR) << 8 & (buttons & SECOND_PAIR) << 2 | buttons & SECOND_PAIR));
    pad_update(pad, buttons);
    return buttons;
}
