#include "menu.h"
#include "pad.h"
#include "settings.h"
#include "text.h"

#define EEPROM_WRITES_MAX 9999
#define WAIT_FOR_BUTTON -1

extern s32 test_exit_time;

s32 test_exit_page_run(s32 first)
{
    if (first) {
        text_clear();
        if (settings_writes <= EEPROM_WRITES_MAX) {
            menu_draw_label(LABEL_EXIT_TEST_MODE);
            test_exit_time = 60;
        } else {
            menu_draw_label(LABEL_EEPROM_WORN);
            menu_draw_label(LABEL_EXIT);
            test_exit_time = WAIT_FOR_BUTTON;
        }
        if (settings_changed)
            settings_save();
    } else if (test_exit_time == WAIT_FOR_BUTTON) {
        if (system_pad.pressed & PAD_TEST)
            return -1;
    } else if (test_exit_time-- == 0) {
        return -1;
    }
    return 0;
}
