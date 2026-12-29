#include "types.h"
#include "eeprom.h"
#include "system.h"

void eeprom_write(const u16 *data, u32 address, s32 count)
{
    eeprom_write_enable();
    interrupts_off();
    while (count-- != 0) {
        eeprom_send_command((address & EEPROM_ADDRESS) | EEPROM_WRITE);
        eeprom_send_word(*data++);
        address++;
        eeprom_wait();
    }
    eeprom_end();
    eeprom_write_disable();
}
