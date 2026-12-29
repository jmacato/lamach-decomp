#include "render.h"
#include "dct.h"

u32 bits_read_32(BitStream *stream)
{
    u32 bits;

    bits_fill(stream);
    if (stream->position == 31) {
        bits = stream->word;
        stream->word = bits_next_32(stream);
    } else {
        bits = stream->word << (31 - stream->position);
        stream->word = bits_next_32(stream);
        bits |= stream->word >> stream->position;
    }
    return bits;
}
