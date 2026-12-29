#include "types.h"
#include "special.h"
#include "eeprom.h"

#define EEPROM_DELAY 2

void eeprom_clock(u32 *port, u32 lines)
{
    s32 i;

    store_le(lines, port);
    i = EEPROM_DELAY;
    while (i-- > 0)
        ;
    store_le(lines | EEPROM_CLOCK, port);
    i = EEPROM_DELAY;
    while (i-- > 0)
        ;
}
