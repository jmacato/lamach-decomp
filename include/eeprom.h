#ifndef EEPROM_H
#define EEPROM_H

#include "types.h"

/* The registers of the clock chip, two digits in each byte. */
typedef struct { u8 weekday, second, minute, hour, day, month, year, century; } Clock;

/* The lines of the EEPROM are on the ports of the inputs. */
#define EEPROM ((u32 *)0xFE040000)
#define EEPROM_INPUT ((volatile u32 *)0xFE040004)

enum {
    EEPROM_IDLE = 0x01,
    EEPROM_DATA = 0x20,
    EEPROM_RELEASE = 0x41,
    EEPROM_SELECT = 0x51,
    EEPROM_CLOCK = 0x80,
    EEPROM_READY = 0x20000000
};

/* The commands. EEPROM_WRITE and EEPROM_READ have the address of a word in the low six bits. */
enum {
    EEPROM_DISABLE = 0x00,
    EEPROM_ENABLE = 0x30,
    EEPROM_WRITE = 0x40,
    EEPROM_READ = 0x80,
    EEPROM_ADDRESS = 0x3F
};

/* The clock chip has one digit in each word. */
#define CLOCK_CHIP ((volatile u32 *)0xFE140000)

extern void eeprom_clock(u32 *port, u32 lines);

extern void eeprom_send_command(u32 command);

extern u16 eeprom_receive_word(void);

extern void eeprom_send_word(u32 word);

extern void eeprom_end(void);

extern void eeprom_read(u32 address, u16 *data, s32 count);

extern void eeprom_write_enable(void);

extern void eeprom_write_disable(void);

extern void eeprom_wait(void);

extern void eeprom_write(const u16 *data, u32 address, s32 count);
#endif
