#include "types.h"
#include "chips.h"
#include "render.h"
#include "text.h"

u32 render_status_print(s32 row)
{
    u32 status = gfx_status_read(0);

    text_locate(5, row + 18);
    text_printf("[%03X,%06X]", status >> 23, status & 0x7FFFFF);
    render_status_bit_23 = status >> 23 & 1;
    render_status_bit_24 = status >> 24 & 1;
    render_status_bit_25 = status >> 25 & 1;
    render_status_bit_26 = status >> 26 & 1;
    render_status_bit_27 = status >> 27 & 1;
    return status;
}
