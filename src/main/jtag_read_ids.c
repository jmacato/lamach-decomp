#include "board.h"
#include "chips.h"

void jtag_read_ids(void)
{
    u32 ids[12];
    ChipPlace place;

    jtag_reset();
    place.instruction = jtag_id_start;
    place.data = ID_DATA_START;
    switch (board_state.long_chain) {
    case 0:
        jtag_transfer_full(ids, jtag_zeros, jtag_mask_none, SHORT_CHAIN_ID_BITS,
                           jtag_id_high, jtag_id_middle, jtag_id_low, jtag_id_length, &place);
        break;
    case 1:
        jtag_transfer_full(ids, jtag_zeros, jtag_mask_none, LONG_CHAIN_ID_BITS,
                           jtag_id_high, jtag_id_middle, jtag_id_low, jtag_id_length, &place);
        break;
    }
}
