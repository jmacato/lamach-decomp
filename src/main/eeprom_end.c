#include "types.h"
#include "eeprom.h"
#include "system.h"

void eeprom_end(void)
{
    eeprom_clock(EEPROM, 0);
    *EEPROM = 0;
    interrupts_on();
}
