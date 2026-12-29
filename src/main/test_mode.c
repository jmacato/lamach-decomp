#include "menu.h"
#include "pad.h"
#include "network.h"
#include "render.h"
#include "sound.h"
#include "text.h"
#include "tiles.h"

/* The secret code of the country page: two bits for each key. */
enum { CODE_SERVICE = 1, CODE_START = 2, CODE_BITS = 2 };

#define PAGE_IS_OPEN 0x80
#define LEAVE_TEST_MODE -1

extern u16 country_page_input;

s32 (*test_pages[])() = {
    memory_test, input_test, output_test_page, sound_test_page, crt_test, game_page, coin_page,
    aim_set_run, bookkeeping_page_run, backup_clear_page_run, test_exit_page_run,
};

void test_mode_run(void)
{
    Menu *menu;
    s32 (*page)();
    s32 result;
    u16 pressed;

    system_flags.channels = TEST_MODE >> 24;
    reset_line_pulse();
    network_stop();
    handlers_reset();
    tiles_init();
    plane_set_mode(LAYER_BACK, -1, 1, -1);
    render_init();
    interrupt_select(0, 0);
    output_port.bits &= 0xF3;
    sound_command(0xA00001);
    menu = &menu_state;
    menu->current = test_menu_count - 1;
    test_menu_draw(test_menu_count - 1);
    menu->changed = 0;
    country_page_input = 0;
    for (;;) {
        flip_wait();
        render_frame_begin();
        pressed = system_pad.pressed;
        if (!(menu->current & PAGE_IS_OPEN)) {
            if (pads[0].pressed & PAD_START)
                country_page_input = country_page_input << CODE_BITS | CODE_START;
            if (pressed & PAD_SERVICE) {
                menu->current = menu_next_item(23, 14, menu->current, test_menu_items,
                                               test_menu_count - 1);
                country_page_input = country_page_input << CODE_BITS | CODE_SERVICE;
            } else if (pressed & PAD_TEST) {
                text_clear();
                menu->item = 0;
                if ((country_page_input & country_page_code) == country_page_code
                        && (country_page_input & country_page_code))
                    page = country_page;
                else
                    page = test_pages[menu->current];
                page(1);
                menu->current |= PAGE_IS_OPEN;
                country_page_input = 0;
            }
        } else {
            result = page(0);
            if (result) {
                menu->current &= ~PAGE_IS_OPEN;
                if (result == LEAVE_TEST_MODE)
                    break;
                test_menu_draw(menu->current);
            }
        }
        render_frame_end();
    }
    test_mode_leave();
}
