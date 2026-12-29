#include "types.h"
#include "eeprom.h"

void eeprom_send_word(u32 word)
{
    u32 *port = EEPROM;
    s32 i = 15;

    do {
        eeprom_clock(port, (word >> 15 & 1) * EEPROM_DATA | EEPROM_SELECT);
        word <<= 1;
    } while (i-- > 0);
}
