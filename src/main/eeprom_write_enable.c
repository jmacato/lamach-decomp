#include "types.h"
#include "eeprom.h"
#include "system.h"

void eeprom_write_enable(void)
{
    interrupts_off();
    eeprom_send_command(EEPROM_ENABLE);
    eeprom_end();
}
