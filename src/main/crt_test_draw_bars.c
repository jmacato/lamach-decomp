#include "menu.h"
#include "special.h"
#include "tiles.h"
#include "text.h"

#define STEPS 16
#define SECOND_PALETTE 0x4000

const u8 crt_test_tiles[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x0F, 0x0F, 0x0F, 0x0F, 0x0F, 0x0F, 0x0F, 0x0F,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};
const u16 crt_test_color_steps[] = { 0x0001, 0x0020, 0x0400, 0x0421 };
const u8 crt_test_bars[] = {
    COLOR(0), SKIP(2),
    REPEAT(8), COLOR(0), COUNT_UP(24, 256), COLOR(1), COUNT_UP(24, 256), SKIP(16), AGAIN,
    REPEAT(8), COLOR(0), COUNT_UP(24, 288), COLOR(1), COUNT_UP(24, 288), SKIP(16), AGAIN,
    REPEAT(8), COLOR(0), COUNT_UP(24, 320), COLOR(1), COUNT_UP(24, 320), SKIP(16), AGAIN,
    REPEAT(8), COLOR(0), COUNT_UP(24, 352), COLOR(1), COUNT_UP(24, 352), SKIP(16), AGAIN,
    COLOR(0), SKIP(1), TILE(48), SKIP(22), TILE(49), TILE(53), SKIP(21), TILE(51), TILE(49),
    END,
};

void crt_test_draw_bars(void)
{
    s32 i, n;
    u32 *out, value, step;

    menu_draw_label(LABEL_CRT_TEST);
    menu_draw_label(LABEL_CONTINUE);
    plane_pair_set_color(1, 128, 128, 128);
    plane_pair_set_color(4, 128, 128, 128);
    for (n = 256; n < 384; n += 8) {
        for (i = 0; i < 16; i += 2) {
            font_expand(crt_test_tiles, TILE_PATTERN(n), 3, i, 0);
            n += 3;
        }
    }
    out = PALETTE + 128;
    for (i = 0; i < 4; i++) {
        step = crt_test_color_steps[i];
        value = 0;
        for (n = 0; n < STEPS; n++) {
            store_le(value, out);
            out++;
            value += step;
        }
        out += SECOND_PALETTE - STEPS;
        for (n = 0; n < STEPS; n++) {
            store_le(value, out);
            out++;
            value += step;
        }
        out -= SECOND_PALETTE;
    }
    plane_pair0_reset_color();
    plane_pair1_reset_color();
    tiles_draw(crt_test_bars, CELL(6, LAYER_2 + 6));
}
