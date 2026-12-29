#include "system.h"
#include "pad.h"

extern Pad system_buttons;
extern Pad dip_switches;

/* The four bits in the other order, and inverted. */
const u8 nibble_reversed[16] = {
    15, 7, 11, 3, 13, 5, 9, 1, 14, 6, 10, 2, 12, 4, 8, 0,
};

void inputs_read(void)
{
    u16 value = system_buttons_read(&system_buttons);

    pad_update(&pads[0], (~INPUTS->player[0] >> 24) | ((value >> 4) & 1) << 8);
    pad_update(&pads[1], (~INPUTS->player[1] >> 24) | ((value >> 5) & 1) << 8);
    value = INPUTS->dip_switches >> 24;
    pad_update(&dip_switches, nibble_reversed[value & 15] << 4 | nibble_reversed[value >> 4]);

    INPUTS->analog = 0;
    {
        Axis *axis = axes;
        s32 count = COUNT(axes);

        while (count-- > 0) {
            s32 last;

            value = INPUTS->analog >> 24;
            last = axis->last = axis->now;
            axis->middle = (s32)(value + last) / 2;
            axis->delta = value - last;
            axis->now = value;
            axis++;
        }
    }
}
