#include "menu.h"
#include "text.h"

/* The first text of an item is its title, the texts of the values follow. */
void assign_list_show(s32 mode, s32 item)
{
    s32 choice;
    const char **text;
    u8 *byte;
    u16 *half;

    switch (assign_items[item].size) {
    case 1:
        byte = assign_items[item].value.byte;
        choice = *byte;
        break;
    case 2:
        half = assign_items[item].value.half;
        choice = *half;
        break;
    case 4:
    default:
        choice = *assign_items[item].value.word;
        break;
    }

    text = assign_items[item].text;
    if (mode == MODE_CHANGE) {
        choice++;
        if (text[choice + 1] == 0)
            choice = 0;
        switch (assign_items[item].size) {
        case 1:
            *byte = choice;
            break;
        case 2:
            *half = choice;
            break;
        case 4:
            *assign_items[item].value.word = choice;
            break;
        }
    }
    text_print(text[choice + 1]);
}
