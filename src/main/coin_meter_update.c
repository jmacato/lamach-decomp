#include "coin.h"
#include "pad.h"
#include "system.h"

#define METER_FRAMES 7

/* For each pulse the coin meter is on for some frames, then off for some frames. */
void coin_meter_update(s32 meter)
{
    Slot *slot = &coin_state.slot[meter];
    s32 bits, bit;

    if (slot->meter_timer) {
        if (--slot->meter_timer == 0) {
            bits = output_port.bits;
            bit = 1 << meter;
            if (!(bits & bit)) {
                slot->meter_pulses--;
            } else {
                slot->meter_timer = METER_FRAMES;
                output_port.bits = bits & ~bit;
            }
        }
    } else if (slot->meter_pulses) {
        slot->meter_timer = METER_FRAMES;
        output_port.bits |= 1 << meter;
    }
    INPUTS->output = output_port.bits << 24;
}
