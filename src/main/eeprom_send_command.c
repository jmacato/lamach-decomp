#include "types.h"
#include "eeprom.h"

void eeprom_send_command(u32 command)
{
    u32 *port = EEPROM;
    u32 lines = EEPROM_SELECT;
    s32 i;

    eeprom_clock(EEPROM, EEPROM_SELECT);
    eeprom_clock(EEPROM, EEPROM_SELECT | EEPROM_DATA);
    i = 7;
    do {
        eeprom_clock(port, lines | (command >> 7 & 1) * EEPROM_DATA);
        command <<= 1;
    } while (i-- != 0);
}
