#include "render.h"

s32 bits_read_1(BitStream *stream)
{
    s32 position;

    bits_fill(stream);
    position = stream->position--;
    return (stream->word & 1 << position) != 0;
}
