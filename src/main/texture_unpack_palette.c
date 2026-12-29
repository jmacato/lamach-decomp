#include "render.h"

typedef union {
    u32 word;
    TextureHeader bits;
    u32 unused[4];
} Header;

/* Unpacks a texture of palette numbers, plain (0 runs) or as runs, to colors. Returns the header. */
u32 texture_unpack_palette(u16 *out, const u32 *packed, const u16 *palettes, s32 number)
{
    Header header;
    const u16 *data;
    const u8 *bytes;
    s32 count, run, palette_count, colors;
    u16 alpha;

    header.word = *packed++;
    data = (const u16 *)packed;
    palette_count = *palettes++;
    if (number >= palette_count)
        number = palette_count - 1;
    colors = *palettes++;
    palettes += colors * number;
    count = *data++;

    if (header.bits.format == TEXTURE_PALETTE_RGB || header.bits.format == TEXTURE_PALETTE_RGB_MASK) {
        if (count == 0) {
            count = TEXTURE_SIZE(header.bits.width) * TEXTURE_SIZE(header.bits.height);
            bytes = (const u8 *)(data + 1);
            while (count-- > 0)
                *out++ = palettes[*bytes++];
        } else {
            while (count-- > 0) {
                u32 value = *data++;
                u16 color = palettes[value >> 8];

                run = (value & 0xFF) + 1;
                while (run-- > 0)
                    *out++ = color;
            }
        }
    } else {
        /* The byte has 5 bits for the color and 3 bits for the alpha. */
        if (count == 0) {
            count = TEXTURE_SIZE(header.bits.width) * TEXTURE_SIZE(header.bits.height);
            bytes = (const u8 *)(data + 1);
            while (count-- > 0) {
                u32 value = *bytes++;

                alpha = (value >> 5 & 7) << 13;
                *out++ = palettes[value & 31] | alpha;
            }
        } else {
            while (count-- > 0) {
                u32 value = *data;
                u16 color;

                alpha = value & 0xE000;
                run = (value & 0xFF) + 1;
                if (alpha >= 0xC000)
                    alpha |= 0x1000;
                data++;
                color = palettes[value >> 8 & 31] | alpha;
                while (run-- > 0)
                    *out++ = color;
            }
        }
    }
    return header.word;
}
