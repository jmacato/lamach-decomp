#include "render.h"

s32 bits_read(BitStream *stream, s32 count)
{
    s32 mask;

    bits_fill(stream);
    stream->position -= count;
    mask = (1 << count) - 1;
    return stream->word >> (stream->position + 1) & mask;
}
