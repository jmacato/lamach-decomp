#include "render.h"
#include "dct.h"

BitStream *bits_open(const u8 *data)
{
    dct_stream.next = data;
    dct_stream.word = bits_next_32(&dct_stream);
    dct_stream.position = 31;
    return &dct_stream;
}
