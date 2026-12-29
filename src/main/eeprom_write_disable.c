#include "types.h"
#include "eeprom.h"
#include "system.h"

void eeprom_write_disable(void)
{
    interrupts_off();
    eeprom_send_command(EEPROM_DISABLE);
    eeprom_end();
}
