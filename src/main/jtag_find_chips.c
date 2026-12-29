#include "board.h"
#include "chips.h"

typedef struct { u8 data, instruction; } ShortPlace;

const ShortPlace jtag_places_short[CHIPS] = {
    { 9, 41 },
    { 8, 36 },
    { 7, 31 },
    { 6, 26 },
    { 5, 22 },
    { 4, 17 },
    { 3, 12 },
    { 2, 8 },
    { 1, 4 },
    { 0, 0 },
    { 6, 26 },
    { 5, 22 },
    { 4, 17 },
    { 3, 12 },
    { 2, 8 },
    { 1, 4 },
    { 0, 0 },
};
const ShortPlace jtag_places_long[CHIPS] = {
    { 16, 72 },
    { 15, 67 },
    { 14, 62 },
    { 13, 57 },
    { 12, 53 },
    { 11, 48 },
    { 10, 43 },
    { 9, 39 },
    { 8, 35 },
    { 7, 31 },
    { 6, 26 },
    { 5, 22 },
    { 4, 17 },
    { 3, 12 },
    { 2, 8 },
    { 1, 4 },
    { 0, 0 },
};

void jtag_find_chips(void)
{
    u32 ids[12];
    s32 i;

    for (i = 0; i < 6; i++)
        jtag_clock(0, 1);
    jtag_clock(0, 0);
    jtag_shift_data(ids, jtag_zeros, jtag_mask_none, SHORT_CHAIN_ID_BITS, 0, ID_DATA_START);
    if ((ids[3] >> 1 & ID_WITHOUT_VERSION) == (VENUS_ID & ID_WITHOUT_VERSION)) {
        board_state.short_chain = 1;
        jtag_instruction_bits = 46;
        jtag_bypass_bits = 9;
        jtag_id_high = 0;
        jtag_id_middle = 0x631;
        jtag_id_low = 0x8FC63FFF;
        jtag_id_length = 46;
        jtag_id_start = 0;
        for (i = 0; i < CHIPS; i++) {
            chip_places[i].data = jtag_places_short[i].data;
            chip_places[i].instruction = jtag_places_short[i].instruction;
        }
    } else {
        for (i = 0; i < 6; i++)
            jtag_clock(0, 1);
        jtag_clock(0, 0);
        jtag_shift_data(ids, jtag_zeros, jtag_mask_none, LONG_CHAIN_ID_BITS, 0, ID_DATA_START);
        if (((ids[7] << 27 | ids[6] >> 5) & ID_WITHOUT_VERSION) == (VENUS_ID & ID_WITHOUT_VERSION)) {
            board_state.long_chain = 1;
            jtag_instruction_bits = 77;
            jtag_bypass_bits = 16;
            jtag_id_high = 0x318;
            jtag_id_middle = 0xC7E31FFF;
            jtag_id_low = 0x8FC63FFF;
            jtag_id_length = 77;
            jtag_id_start = 0;
            for (i = 0; i < CHIPS; i++) {
                chip_places[i].data = jtag_places_long[i].data;
                chip_places[i].instruction = jtag_places_long[i].instruction;
            }
        } else {
            for (i = 0; i < CHIPS; i++) {
                chip_places[i].data = jtag_places_short[i].data;
                chip_places[i].instruction = jtag_places_short[i].instruction;
            }
        }
    }
    for (i = 0; i < 6; i++)
        jtag_clock(0, 1);
    jtag_clock(0, 0);
}
