#include "menu.h"
#include "pad.h"
#include "audit.h"
#include "text.h"

#define CHOICES_X 24
#define CHOICES_Y 16

enum { CHOICE_YES, CHOICE_NO };
enum { STATE_CHOOSE, STATE_CLEAR, STATE_DONE };

const char *const backup_clear_choices[] = { "YES(CLEAR)   ", "NO (CANCEL)  " };

s32 backup_clear_page_run(s32 first)
{
    if (first) {
        menu_draw_label(LABEL_BACKUP_CLEAR);
        menu_draw_label(LABEL_SELECT);
        menu_next_item(CHOICES_X, CHOICES_Y, CHOICE_YES, backup_clear_choices, CHOICE_NO);
        menu_state.choice = CHOICE_NO;
        return 0;
    }

    switch (menu_state.item) {
    case STATE_CHOOSE:
        if (system_pad.pressed & PAD_SERVICE)
            menu_state.choice = menu_next_item(CHOICES_X, CHOICES_Y, menu_state.choice, backup_clear_choices,
                CHOICE_NO);
        if (system_pad.pressed & PAD_TEST) {
            Menu *menu = &menu_state;

            if (menu->choice != CHOICE_YES)
                return 1;
            menu->item = STATE_CLEAR;
            menu->timer = 30;
            text_locate(CHOICES_X, CHOICES_Y + 2);
            text_erase(backup_clear_choices[CHOICE_NO]);
            label_erase(&menu_labels[LABEL_SELECT]);
            bookkeeping_clear();
        }
        break;
    case STATE_CLEAR:
        if (menu_state.timer-- == 0) {
            menu_draw_label(LABEL_COMPLETED);
            menu_draw_label(LABEL_EXIT);
            menu_state.item = STATE_DONE;
        }
        break;
    case STATE_DONE:
    default:
        if (system_pad.pressed & PAD_TEST)
            return 1;
        break;
    }
    return 0;
}
