#include "render.h"
#include "dct.h"

/* Unpacks a texture and returns its header. */
u32 texture_unpack_dct(void *out, const u32 *packed)
{
    BitStream *stream = bits_open((const u8 *)packed);

    if (!stream)
        return -2;
    return dct_decode(stream, out);
}
