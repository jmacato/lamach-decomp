#include "render.h"

s32 bits_read_2(BitStream *stream)
{
    s32 position;

    bits_fill(stream);
    position = stream->position;
    stream->position = position - 2;
    return stream->word >> (position - 1) & 3;
}
