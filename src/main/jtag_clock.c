#include "types.h"
#include "special.h"
#include "board.h"
#include "chips.h"

typedef struct {
    u32 run : 1, clock : 1, data : 1, spare : 2, select : 1;
} Pins;
typedef struct { u32 pins : 8; } Port;
typedef union { u32 word; Pins pins; Port port; } JtagCommand;
#define CLOCK 0x40000000
#define WAIT() { s32 i; for (i = 0; i < 255; i++); }

u8 jtag_clock(u8 data, u8 select)
{
    JtagCommand command;
    u32 value;

    command.port.pins = 0;
    command.pins.select = select;
    command.pins.data = data;
    command.pins.run = 1;
    command.pins.clock = 0;
    BOARD->jtag_out = command.word & ~CLOCK & 0xFF000000;
    WAIT();
    sync();
    value = (BOARD->jtag_in >> 29 & 1) << 5;
    WAIT();
    sync();
    isync();
    command.pins.clock = 1;
    BOARD->jtag_out = command.word & 0xFF000000;
    WAIT();
    return value >> 5;
}
