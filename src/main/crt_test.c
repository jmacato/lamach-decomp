#include "menu.h"
#include "pad.h"
#include "tiles.h"
#include "text.h"

const u8 crt_test_grid[] = {
    COLOR(0), CLEAR(4096, 0),
    TILE(23), REPEAT(29), TILE(21), TILE(29), AGAIN, TILE(21), TILE(24), SKIP(3),
    REPEAT(22), TILE(22), REPEAT(30), SKIP(1), TILE(22), AGAIN, SKIP(3),
        TILE(27), REPEAT(29), TILE(21), TILE(31), AGAIN, TILE(21), TILE(28), SKIP(3),
    AGAIN,
    TILE(22), REPEAT(30), SKIP(1), TILE(22), AGAIN, SKIP(3),
    TILE(25), REPEAT(29), TILE(21), TILE(30), AGAIN, TILE(21), TILE(26),
    MOVE(-2727), FILL(17, 0), MOVE(2218), FILL(27, 0),
    END,
};

s32 crt_test(s32 first)
{
    if (first) {
        crt_test_draw_bars();
    } else if (system_pad.pressed & PAD_TEST) {
        Menu *menu = &menu_state;

        if (menu->item) {
            plane_clear(2);
            return 1;
        }
        tiles_draw(crt_test_grid, CELL(1, LAYER_2 + 1));
        text_locate(36, 5);
        text_put('2');
        menu_draw_label(LABEL_EXIT);
        menu->item = 1;
    }
    return 0;
}
