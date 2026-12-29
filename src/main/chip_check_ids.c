#include "board.h"
#include "chips.h"
#include "text.h"

#define JUPITER_ID 0x416C7057
#define JUPITER_ID_NEW 0x516C7057
#define MERCURY_ID 0x416C3057
#define EARTH_ID 0x416C5057
#define EARTH_ID_NEW 0x516C5057
#define MARS_ID 0x316C6057

enum { JUPITER_BAD = 1, MERCURY_BAD = 2, VENUS_BAD = 4, EARTH_BAD = 8, MARS_BAD = 16 };

void chip_check_ids(void)
{
    u32 data[12];
    ChipPlace place;
    s32 bad = 0;
    s32 row;
    u32 jupiter, mercury, venus, earth1, earth2, mars1, mars2, mars3, mars4;

    place.instruction = jtag_id_start;
    place.data = ID_DATA_START;
    if (board_state.long_chain) {
        jtag_transfer(data, jtag_zeros, jtag_mask_none, LONG_CHAIN_ID_BITS,
                      jtag_id_high, jtag_id_middle, jtag_id_low, jtag_id_length, &place);
        jupiter = data[9] << 27 | data[8] >> 5;
        mercury = data[8] << 27 | data[7] >> 5;
        venus = data[7] << 27 | data[6] >> 5;
        earth1 = data[6] << 27 | data[5] >> 5;
        mars1 = data[5] << 28 | data[4] >> 4;
        mars2 = data[4] << 28 | data[3] >> 4;
        earth2 = data[3] << 31 | data[2] >> 1;
        mars3 = data[1];
        mars4 = data[0];
        if (jupiter != JUPITER_ID && jupiter != JUPITER_ID_NEW)
            bad |= JUPITER_BAD;
        if (mercury != MERCURY_ID)
            bad |= MERCURY_BAD;
        if (venus != VENUS_ID)
            bad |= VENUS_BAD;
        if ((earth1 != EARTH_ID && earth1 != EARTH_ID_NEW)
                || (earth2 != EARTH_ID && earth2 != EARTH_ID_NEW))
            bad |= EARTH_BAD;
        if (mars1 != MARS_ID || mars2 != MARS_ID
                || mars3 != MARS_ID || mars4 != MARS_ID)
            bad |= MARS_BAD;
    } else {
        jtag_transfer(data, jtag_zeros, jtag_mask_none, SHORT_CHAIN_ID_BITS,
                      jtag_id_high, jtag_id_middle, jtag_id_low, jtag_id_length, &place);
        jupiter = data[6] << 31 | data[5] >> 1;
        mercury = data[5] << 31 | data[4] >> 1;
        venus = data[4] << 31 | data[3] >> 1;
        earth1 = data[3] << 31 | data[2] >> 1;
        mars1 = data[1];
        mars2 = data[0];
        if (jupiter != JUPITER_ID)
            bad |= JUPITER_BAD;
        if (mercury != MERCURY_ID)
            bad |= MERCURY_BAD;
        if (venus != VENUS_ID)
            bad |= VENUS_BAD;
        if (earth1 != EARTH_ID)
            bad |= EARTH_BAD;
        if (mars1 != MARS_ID || mars2 != MARS_ID)
            bad |= MARS_BAD;
    }
    if (bad) {
        text_locate(5, 10);
        text_print("ILLEGAL ASIC ID ...");
        row = 12;
        if (bad & JUPITER_BAD) {
            text_locate(5, row++);
            text_printf("JUPITER(%08x) %08x", JUPITER_ID, jupiter);
        }
        if (bad & MERCURY_BAD) {
            text_locate(5, row++);
            text_printf("MERCURY(%08x) %08x", MERCURY_ID, mercury);
        }
        if (bad & VENUS_BAD) {
            text_locate(5, row++);
            text_printf("VENUS  (%08x) %08x", VENUS_ID, venus);
        }
        if (bad & EARTH_BAD) {
            text_locate(5, row++);
            text_printf("EARTH  (%08x) %08x,%08x", EARTH_ID, earth1, earth2);
        }
        if (bad & MARS_BAD) {
            text_locate(5, row++);
            text_printf("MARS   (%08x) %08x,%08x,%08x,%08x", MARS_ID,
                        mars1, mars2, mars3, mars4);
        }
        for (;;)
            ;
    }
}
