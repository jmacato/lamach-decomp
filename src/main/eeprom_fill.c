#include "types.h"
#include "eeprom.h"
#include "system.h"

#define EEPROM_WRITE_ALL 0x10

void eeprom_fill(u32 word)
{
    eeprom_write_enable();
    interrupts_off();
    eeprom_send_command(EEPROM_WRITE_ALL);
    eeprom_send_word(word);
    eeprom_wait();
    eeprom_end();
    eeprom_write_disable();
}
