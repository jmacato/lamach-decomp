#include "types.h"
#include "chips.h"
#include "render.h"

#define COUNT_BITS 0x7FFFFF

/* Words 5 to 8 of the status hold a new value only when bit 0 is set. */
#define STATUS_VALID 1

extern s32 render_count;
extern s32 render_counts[4];
extern s32 render_status_5;
extern s32 render_status_6;
extern s32 render_status_7;
extern s32 render_status_8;

/* Returns 0 when the chip gives no status. */
s32 render_status_read(void)
{
    u32 *status = gfx_status_read_all();

    if (status) {
        render_status_bit_23 = status[0] >> 23 & 1;
        render_status_bit_24 = status[0] >> 24 & 1;
        render_status_bit_25 = status[0] >> 25 & 1;
        render_status_bit_26 = status[0] >> 26 & 1;
        render_status_bit_27 = status[0] >> 27 & 1;
        render_count = status[0] & COUNT_BITS;
        render_counts[0] = status[1] & COUNT_BITS;
        render_counts[1] = status[2] & COUNT_BITS;
        render_counts[2] = status[3] & COUNT_BITS;
        render_counts[3] = status[4] & COUNT_BITS;
        if (status[5] & STATUS_VALID)
            render_status_5 = status[5];
        if (status[6] & STATUS_VALID)
            render_status_6 = status[6];
        if (status[7] & STATUS_VALID)
            render_status_7 = status[7];
        if (status[8] & STATUS_VALID)
            render_status_8 = status[8];
        return 1;
    }
    return 0;
}
