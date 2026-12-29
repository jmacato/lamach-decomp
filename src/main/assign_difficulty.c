#include "menu.h"
#include "settings.h"
#include "tiles.h"
#include "game.h"
#include "text.h"

#define LEVELS 16
#define LEVEL_SHIFT 4

const char *const assign_slider_text[] = { "easy            hard" };
const u8 assign_slider_color[] = { COLOR(0), END };
const u8 assign_slider_active_color[] = { COLOR(1), END };
const u8 assign_slider_frame[] = {
    FILL(1, TILE_TOP_CORNER), FILL(LEVELS, TILE_TOP), SKIP(47),
    FILL(1, TILE_SIDE), SKIP(63),
    FILL(1, TILE_BOTTOM_CORNER), FILL(LEVELS, TILE_BOTTOM),
    END,
};

void assign_difficulty_show(s32 mode, s32 item)
{
    s32 on, off;
    u32 level;
    u32 i;

    font_expand(game_page_bar_tiles, TILE_PATTERN(TILE_BOTTOM), 6, 0, 0);
    font_expand_4_colors(assign_slider_bar_tiles, TILE_PATTERN(TILE_BAR), 2, 0, 0);
    SLIDER_COLOR = byte_swap(SLIDER_DARK_RED);
    SLIDER_COLOR_HIGH = byte_swap(SLIDER_DARK_RED);
    if (item == menu_state.item)
        tiles_draw(assign_slider_active_color, CELL(0, 0));
    else
        tiles_draw(assign_slider_color, CELL(0, 0));
    tiles_draw(assign_slider_frame, CELL(23 + assign_item_x, assign_item_y - 1));
    text_locate(assign_item_x + 22, assign_item_y - 2);
    text_print(assign_slider_text[0]);

    if (mode == MODE_CHANGE)
        game_settings.difficulty += 1 << LEVEL_SHIFT;
    if (item == menu_state.item) {
        on = COLORED_TILE(TILE_BAR, 1);
        off = COLORED_TILE(TILE_SIDE, 1);
    } else {
        on = COLORED_TILE(TILE_BAR, 0);
        off = COLORED_TILE(TILE_SIDE, 0);
    }
    level = game_settings.difficulty >> LEVEL_SHIFT;
    for (i = 0; i <= level; i++)
        tile_write(on, CELL(24 + assign_item_x + i, assign_item_y));
    for (; i < LEVELS; i++)
        tile_write(off, CELL(24 + assign_item_x + i, assign_item_y));
}
