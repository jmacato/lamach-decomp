#include "menu.h"
#include "text.h"

void menu_draw_mark(s32 x, s32 y, u8 row, s32 letter)
{
    text_locate(x, y + row * 2);
    text_put(letter);
}

void menu_draw_cursor(s32 x, s32 y, u8 row)
{
    text_highlight_on();
    menu_draw_mark(x, y, row, '>');
    text_highlight_off();
}

u8 menu_next_item(s32 x, s32 y, u8 row, const char *const *list, u32 last)
{
    u8 next;

    menu_draw_mark(x, y, row, ' ');
    text_locate(x + 2, y + row * 2);
    text_print(list[row]);
    next = row + 1;
    next = next <= last ? next : 0;
    text_highlight_on();
    menu_draw_mark(x, y, next, '>');
    text_locate(x + 2, y + next * 2);
    text_print(list[next]);
    text_highlight_off();
    return next;
}

void label_draw(const Label *label)
{
    text_locate(label->x, label->y);
    text_set_highlight(label->color);
    text_print(label->text);
}

void labels_draw(const Label *label, s32 count)
{
    while (count--)
        label_draw(label++);
}

void menu_draw_label(s32 id)
{
    label_draw(&menu_labels[id]);
}

void label_erase(const Label *label)
{
    text_locate(label->x, label->y);
    text_erase(label->text);
}

void menu_draw_list(s32 x, s32 y, s32 row, const char *const *list, u32 count)
{
    u32 i;

    text_locate(x, y);
    for (i = 0; i < count; i++) {
        text_set_highlight(i == row);
        text_print(*list++);
    }
    text_highlight_off();
}

void test_menu_draw(s32 item)
{
    text_clear();
    menu_draw_label(LABEL_TEST_MENU);
    menu_draw_list(25, 14, item, test_menu_items, test_menu_count);
    menu_draw_cursor(23, 14, item);
    menu_draw_label(LABEL_SELECT);
}
