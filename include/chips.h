#ifndef CHIPS_H
#define CHIPS_H

#include "types.h"

/* The place of a chip in the JTAG chain: the bits in front of it, for data and for instructions. */
typedef struct { u32 data, instruction; } ChipPlace;

enum {
    CHIP_JUPITER, CHIP_MERCURY, CHIP_VENUS, CHIP_EARTH_1,
    CHIP_MARS_1 = 5, CHIP_MARS_2,
    CHIP_EARTH_2 = 10,
    CHIP_MARS_3 = 12, CHIP_MARS_4,
    CHIPS = 17
};

extern ChipPlace chip_places[CHIPS];

/* Instructions that all chips have, and modes of the Jupiter and the Mercury chip. */
enum { MODE_REGISTER = 8, CLEAR_REGISTER = 10, INSTRUCTION_BITS = 5 };
enum { JUPITER_GAMMA = 0x100000, JUPITER_RUN = 0x24000008 };
enum { MERCURY_DRAW = 0, MERCURY_WRITE = 4 };

/* The identifiers of all chips of a chain start behind three other bits. */
enum { ID_DATA_START = 3, SHORT_CHAIN_ID_BITS = 196, LONG_CHAIN_ID_BITS = 296 };

/* The first four bits of an identifier are the version of the chip. */
#define VENUS_ID 0x316C4057
#define ID_WITHOUT_VERSION 0xFFFFFFF

extern const u32 jtag_mask_all[];
extern const u32 jtag_mask_none[];
extern const u32 jtag_zeros[];
extern u8 jtag_instruction_bits;
extern u8 jtag_bypass_bits;
extern u8 jtag_id_length;
extern u8 jtag_id_start;
extern u32 jtag_id_high;
extern u32 jtag_id_middle;
extern u32 jtag_id_low;
extern u32 jtag_last_high;
extern u32 jtag_last_middle;
extern u32 jtag_last_low;
extern u32 jtag_last_length;
extern u32 jtag_last_start;
extern u8 jtag_restart_needed;

extern void mercury_set_mode(s32 command);

extern void gfx_init(void);

extern void chip_check_ids(void);

extern void jtag_find_chips(void);

extern void jtag_transfer(u32 *reply, const u32 *send, const u32 *mask, u32 bits, u32 high, u32 middle, u32 low,
    u32 length, const ChipPlace *place);

extern void jtag_restart(void);

extern void gfx_config_write(u32 offset, u32 mask, u32 value);

extern u32 gfx_config_read(u32 offset);

extern u32 gfx_register_read(u32 offset);

extern u32 *gfx_status_read_all(void);

extern u32 gfx_status_read();

extern u8 jtag_clock(u8 data, u8 select);

extern void jtag_reset(void);

extern void jtag_shift_data(u32 *reply, const u32 *send, const u32 *mask, u32 end, u8 selected, u32 start);

extern void jtag_shift_instruction(u32 high, u32 middle, u32 low, u32 length, u32 start);

extern void jtag_transfer_full(u32 *reply, const u32 *send, const u32 *mask, u32 bits, u32 high, u32 middle, u32 low,
    u32 length, const ChipPlace *place);

extern void jtag_read_ids(void);

extern u32 chip_write_mode();

extern void mars_write_mode();
#endif
