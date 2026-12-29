#include "render.h"

s32 bits_read_4(BitStream *stream)
{
    s32 position;

    bits_fill(stream);
    position = stream->position;
    stream->position = position - 4;
    return stream->word >> (position - 3) & 15;
}
