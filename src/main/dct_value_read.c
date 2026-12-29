#include "render.h"
#include "dct.h"

/* Reads one value of a block. The first two bits tell its length, or 0 for a run of zeros. */
s32 dct_value_read(BitStream *stream)
{
    s32 value = 0;
    s32 kind;
    s32 length;

    if (dct_zero_count > 0) {
        dct_zero_count--;
    } else {
        kind = bits_read_2(stream);
        if (kind == 0) {
            dct_zero_count = bits_read_4(stream);
        } else {
            if (kind == 1)
                length = bits_read_1(stream) + 1;
            else
                length = bits_read_2(stream) + kind * 4 - 5;
            value = bits_read(stream, length);
            if ((value >> (length - 1) & 1) == 0)
                value = value - (1 << length) + 1;
        }
    }
    return value;
}
