#include "types.h"
#include "ram.h"
#include "chips.h"
#include "menu.h"
#include "render.h"
#include "text.h"
#include "tiles.h"

extern Chip ram_test_results[];
extern s32 ram_test_count;

static const char *const good = "GOOD";
static const char *const bad = "BAD";

/* The color RAM and the RAM of the tile layers. */
const Ram ram_test_banks[] = {
    { { 17, 18 }, PALETTE, 0x8000, 0xFF000000, 0xFFFF0000, 2 },
    { { 94 }, TILE_PIXELS, 0x40000, 0xFFFFFFFF, 0xFFFFFFFF, 1 },
    { { 0 } },
};

void ram_test_draw(void)
{
    u32 i;

    text_locate(8, 8);
    text_print("<RAM>");
    for (i = 0; i < ram_test_count; i++) {
        if (i & 1)
            text_locate(33, (i >> 1) + 10);
        else
            text_locate(10, (i >> 1) + 10);
        text_printf("IC%02d :%s", ram_test_results[i].number, ram_test_results[i].good ? good : bad);
    }
}

u8 ram_test_bank(u8 id)
{
    u8 broken = 0;
    u32 lanes = ram_test_banks[id].lanes;
    s32 count = ram_test_banks[id].count;
    u32 pattern = 0x76543210;
    u32 bits = ram_test_banks[id].bits;
    u32 *base = ram_test_banks[id].base;
    u32 lane = ram_test_banks[id].lane;
    s32 i, left;
    u32 *p, value, diff, mask, n;

    for (i = 15; i >= 0; i--) {
        p = base;
        pattern <<= 4;
        value = pattern | i;
        pattern = value;
        for (left = count - 1; left >= 0; left--) {
            *p++ = value;
            value += PATTERN_STEP;
        }
        p = base;
        value = pattern;
        for (left = count - 1; left >= 0; left--) {
            diff = (value ^ *p++) & bits;
            if (diff) {
                mask = lane;
                for (n = 0; n < lanes; n++) {
                    if (diff & mask) {
                        broken |= 1 << n;
                        bits &= ~mask;
                    }
                    mask >>= 8;
                }
                if (bits == 0)
                    return broken;
            }
            value += PATTERN_STEP;
        }
        if (bits == 0)
            break;
    }
    return broken;
}

void ram_test_run(void)
{
    u8 i, j, n, broken;

    n = 0;
    for (i = 0; ram_test_banks[i].chips[0]; i++) {
        broken = ram_test_bank(i);
        for (j = 0; j < ram_test_banks[i].lanes; j++) {
            ram_test_results[n].number = ram_test_banks[i].chips[j];
            if ((broken >> j & 1) == 0)
                ram_test_results[n].good = 1;
            else
                ram_test_results[n].good = 0;
            n++;
        }
    }
    ram_test_count = n;
    gfx_init();
    tiles_init();
    render_init();
    ram_test_draw();
}
