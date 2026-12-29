#include "types.h"
#include "eeprom.h"
#include "system.h"

void eeprom_read(u32 address, u16 *data, s32 count)
{
    interrupts_off();
    while (count-- != 0) {
        eeprom_send_command((address & EEPROM_ADDRESS) | EEPROM_READ);
        *data++ = eeprom_receive_word();
        eeprom_clock(EEPROM, EEPROM_IDLE);
        address++;
    }
    eeprom_end();
}
