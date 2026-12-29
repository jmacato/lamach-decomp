#include "menu.h"
#include "pad.h"
#include "tiles.h"
#include "text.h"

enum { GUN_BUTTONS, CABINET_BUTTONS };
enum { PLAYER_1, PLAYER_2, CABINET, DIP_SWITCHES };
enum { PLAYER_1_X, PLAYER_2_X, PLAYER_1_Y, PLAYER_2_Y, AXES };

extern s32 input_test_count;

const Label input_test_labels[] = {
    { 24, 7, 0, "INPUT TEST" },
    { 25, 10, 0, "PLAYER 1" },
    { 42, 10, 0, "PLAYER 2" },
    { 6, 12, 0, "TRIGGER" },
    { 6, 13, 0, "START" },
    { 6, 14, 0, "COIN CHUTE #1\nCOIN CHUTE #2\nSERVICE\nTEST" },
    { 19, 22, 0, "8   7   6   5   4   3   2   1" },
    { 6, 23, 0, "DIPSWITCH" },
    { 5, 28, 0, "VOLUME" },
    { 5, 30, 0, "PLAYER1_X\nPLAYER1_Y\nPLAYER2_X\nPLAYER2_Y" },
};
const char input_test_on[] = "ON ";
const char input_test_off[] = "OFF";

/* The frame around the four bars. */
const u8 input_test_frame[] = {
    REPEAT(4),
        TILE(25), FILL(15, 21), TILE(30), FILL(15, 21), TILE(26), SKIP(31),
    AGAIN,
    END,
};
const u8 input_test_fill_order[] = {
    0, 4, 8, 12, 2, 6, 10, 14, 1, 5, 9, 13, 3, 7, 11, 15,
    0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15,
};

#define STATE(on) ((on) ? input_test_on : input_test_off)

void input_test_draw_buttons(s32 column, s32 row, s32 pad, s32 buttons)
{
    s32 held = pads[pad].held;

    switch (buttons) {
    case GUN_BUTTONS:
        text_locate(column, row);
        text_printf("%s\n", STATE(held & PAD_TRIGGER));
        text_printf("%s\n", STATE(held & PAD_START));
        break;
    case CABINET_BUTTONS:
        text_locate(column, row);
        text_printf("%s\n", STATE(held & PAD_COIN1));
        text_printf("%s\n", STATE(held & PAD_COIN2));
        text_printf("%s\n", STATE(held & PAD_SERVICE));
        text_printf("%s\n", STATE(held & PAD_TEST));
        break;
    }
}

void input_test_draw_dips(void)
{
    u16 switches;
    s32 i;

    text_locate(18, 23);
    switches = pads[DIP_SWITCHES].held;
    i = 8;
    while (i-- > 0) {
        text_printf("%s ", STATE(switches & 0x80));
        switches <<= 1;
    }
}

void input_test_draw_volumes(void)
{
    s32 bars[AXES][8];
    s32 (*row)[8];
    s32 i;

    text_locate(15, 30);
    row = bars;
    for (i = AXES; i > 0; i--) {
        s32 axis = 0;
        s32 value, bar;

        switch (i) {
        case 4:
            axis = PLAYER_1_X;
            break;
        case 3:
            axis = PLAYER_1_Y;
            break;
        case 2:
            axis = PLAYER_2_X;
            break;
        case 1:
            axis = PLAYER_2_Y;
            break;
        }
        value = axes[axis].now;
        bar = -(value << 16);
        text_printf("%2xH\n", value);
        (*row)[0] = (*row)[1] = (*row)[2] = (*row)[3] = (*row)[4] = (*row)[5] = (*row)[6] = (*row)[7] = bar;
        row++;
    }
    line_scroll_write(bars[0], LINE_SCROLL(1, 30 * 8), 16);
}

s32 input_test(s32 first)
{
    if (first) {
        plane_line_scroll_on(2);
        plane_window_open(0, 168, 240, 455, 271);
        labels_draw(input_test_labels, COUNT(input_test_labels));
        menu_draw_label(LABEL_TWO_BUTTONS_EXIT);
        tiles_draw(input_test_frame, CELL(19, LAYER_2 + 30));
        plane_scroll_fixed(2, 0, 0xFFFC0000);
        text_select_plane(1);
        text_locate(19, 30);
        text_highlight_on();
        text_print("v\nv\nv\nv\n");
        text_select_plane(0);
        text_highlight_off();
        input_test_count = 0;
    } else {
        if ((system_pad.pressed & PAD_TEST) && (system_pad.held & PAD_SERVICE)) {
            plane_scroll_fixed(2, 0, 0);
            plane_window_close(0, 168, 240, 455, 271);
            plane_clear(2);
            return 1;
        }
        input_test_draw_buttons(28, 12, PLAYER_1, GUN_BUTTONS);
        input_test_draw_buttons(45, 12, PLAYER_2, GUN_BUTTONS);
        input_test_draw_buttons(28, 14, CABINET, CABINET_BUTTONS);
        input_test_draw_dips();
        input_test_draw_volumes();
    }
    return 0;
}
