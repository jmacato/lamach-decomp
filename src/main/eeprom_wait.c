#include "types.h"
#include "eeprom.h"

void eeprom_wait(void)
{
    u32 *port = EEPROM;
    volatile u32 *input = EEPROM_INPUT;

    eeprom_clock(EEPROM, EEPROM_IDLE);
    eeprom_clock(EEPROM, EEPROM_IDLE);
    do {
        eeprom_clock(port, EEPROM_SELECT);
    } while (*input & EEPROM_READY);
    do {
        eeprom_clock(port, EEPROM_SELECT);
    } while (!(*input & EEPROM_READY));
    eeprom_clock(port, EEPROM_IDLE);
    eeprom_clock(port, EEPROM_IDLE);
    eeprom_clock(port, EEPROM_IDLE);
    eeprom_clock(port, EEPROM_IDLE);
}
