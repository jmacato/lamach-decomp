#include "system.h"
#include "text.h"
#include "tiles.h"

typedef struct {
    const u16 *source;
    u32 *target;
    u16 size;
    u16 repeats;
} Palette;

enum { CHARACTERS = 128, ALL_PLANES = 15 };

const u16 font_palette[16] = {
    0x8000, 0x6739, 0x5294, 0x6318, 0x5000, 0x0280, 0x5280, 0x0014,
    0x5014, 0x0294, 0x3C00, 0x01E0, 0x3DE0, 0x000F, 0x3C0F, 0x01EF,
};
const u16 font_palette_high[16] = {
    0x8000, 0x0294, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
};
const Palette font_palettes[] = {
    { font_palette, PALETTE, 16, 1024 },
    { font_palette_high, PALETTE_HIGH, 16, 1024 },
};

void tiles_init(void)
{
    const Palette *palette;
    s32 count;
    u32 *target;
    s32 repeats;

    tile_registers.scroll[0].x = tile_registers.scroll[0].y = tile_registers.scroll[1].x
        = tile_registers.scroll[1].y = tile_registers.scroll[2].x = tile_registers.scroll[2].y
        = tile_registers.scroll[3].x = tile_registers.scroll[3].y = 0;
    tile_registers.mode = ALL_PLANES * PLANE_16_COLORS + 3 * PLANE_FRONT;
    tile_registers.planes = ALL_PLANES;
    if (!(board_state.tile_version & TILE_CHIP_640)) {
        tile_registers.width = 496;
        tile_registers.height = 384;
    } else {
        tile_registers.width = 640;
        tile_registers.height = 480;
    }
    text_init();

    run_flags &= ~RUN_TILES_LOCKED;
    TILE_CHIP->control = 0;
    TILE_CHIP->flip_line = 238 << 24;
    TILE_CHIP->pair_color[0] = 0x80808080;
    TILE_CHIP->pair_color[1] = 0x80808080;

    mem_fill_words(0, PLANE_CELLS, 8192);
    mem_fill_words(0x800080, PLANE_LINE_SCROLLS, 1024);
    mem_fill_words(-1, PLANE_WINDOWS, 512);

    font_expand(font_8x8, TILE_PATTERN(0), CHARACTERS, 0, 0);
    font_expand_tall(font_8x8, TILE_PATTERN(128), CHARACTERS, 0, 0);
    font_expand_double(font_8x8, TILE_PATTERN(384), CHARACTERS, 0, 0);
    text_set_tall_font(CHARACTERS);
    text_set_double_font(CHARACTERS * 3);

    palette = font_palettes;
    count = 2;
    while (count-- > 0) {
        target = palette->target;
        repeats = palette->repeats;
        while (repeats-- > 0) {
            mem_copy_half_swapped(palette->source, target, palette->size);
            target += 16;
        }
        palette++;
    }
    TILE_CHIP->pair_color[0] = 0;
    TILE_CHIP->pair_color[1] = 0;
}
