#include "types.h"
#include "special.h"
#include "eeprom.h"

u16 eeprom_receive_word(void)
{
    u32 *port = EEPROM;
    volatile u32 *input = EEPROM_INPUT;
    u32 word = 0;
    s32 i = 15;

    do {
        eeprom_clock(port, EEPROM_SELECT);
        sync();
        word = word << 1 | (*input >> 29 & 1) * EEPROM_DATA;
    } while (i-- != 0);
    eeprom_clock(port, EEPROM_RELEASE);
    eeprom_clock(port, EEPROM_IDLE);
    return word >> 5;
}
