#include "menu.h"
#include "pad.h"
#include "text.h"

extern s32 assign_last_item;
extern void menu_draw_mark();

static __inline__ void assign_title_draw(s8 item)
{
    text_locate(assign_item_x, assign_item_y);
    if (item == menu_state.item)
        menu_draw_mark(assign_item_x, assign_item_y, 0, '>');
    else
        menu_draw_mark(assign_item_x, assign_item_y, 0, ' ');
    text_locate(assign_item_x + 2, assign_item_y);
    text_print(*assign_items[item].text);
    text_locate(assign_item_x + assign_value_x, assign_item_y);
}

s32 assign_menu_run(s32 first)
{
    s32 item;

    if (first) {
        item = 0;
        while (assign_items[item++].show != assign_exit_show)
            ;
        assign_last_item = item - 1;
        menu_state.item = assign_last_item;
        item = 0;
        do {
            text_set_highlight(menu_state.item == item);
            assign_item_locate(item);
            assign_title_draw(item);
            assign_items[item].show(MODE_SHOW, item);
            text_highlight_off();
            item++;
        } while ((u32)assign_last_item >= item);
        menu_draw_label(LABEL_GAME_ASSIGNMENTS);
        menu_draw_label(LABEL_SELECT);
    } else {
        if (system_pad.pressed & PAD_SERVICE) {
            s32 last = menu_state.item;
            s32 next = last + 1;

            if (assign_last_item == last)
                next = 0;
            menu_state.item = next;
            text_highlight_on();
            assign_item_locate(next);
            assign_title_draw(next);
            assign_items[next].show(MODE_SHOW, next);
            text_highlight_off();
            assign_item_locate(last);
            assign_title_draw(last);
            assign_items[last].show(MODE_SHOW, last);
        }
        if (system_pad.pressed & PAD_TEST) {
            if (assign_last_item == menu_state.item)
                return 1;
            menu_state.changed = 1;
            text_highlight_on();
            assign_item_locate(menu_state.item);
            text_locate(assign_item_x + assign_value_x, assign_item_y);
            assign_items[menu_state.item].show(MODE_CHANGE, menu_state.item);
            text_highlight_off();
        }
    }
    return 0;
}
