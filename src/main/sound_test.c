#include "translate.h"
#include "menu.h"
#include "pad.h"
#include "settings.h"
#include "sound.h"
#include "text.h"

#define ITEM_EXIT (sound_test_item_count - 1)
#define ITEM_MUTE (sound_test_item_count - 2)
#define ITEM_SHAKER 4
#define OUTPUT_MUTE 0x80
#define DONE_TIME 60

extern u16 sound_test_mute_timer;
extern s32 sound_test_number;

void sound_test_number_show(s32 x, s32 y, s32 number)
{
    text_highlight_on();
    text_locate(x, y);
    text_printf("%3d", number);
    text_locate(x - 5, y);
    text_highlight_off();
}

void sound_test_stop(void)
{
    sound_send(COMMAND_STOP_ALL);
}

void sound_test_command(s32 command)
{
    sound_send(command);
}

s32 sound_test_page(s32 start)
{
    if (start) {
        sound_test_mute_timer = 0;
        menu_state.item = ITEM_EXIT;
        sound_test_number = 0;
        menu_draw_cursor(20, 15, menu_state.item);
        menu_draw_list(22, 15, menu_state.item, sound_test_items, sound_test_item_count);
        if (!game_settings.cabinet) {
            text_locate(22, 23);
            text_printf("                       ");
        }
        menu_draw_label(8);
        menu_draw_label(5);
    } else {
        u16 keys = system_pad.pressed;

        if (keys & PAD_SERVICE) {
            sound_test_stop();
            sound_test_number = 0;
            sound_test_mute_timer = 0;
            menu_state.item = menu_next_item(20, 15, menu_state.item, sound_test_items, ITEM_EXIT);
            if (menu_state.item == ITEM_SHAKER) {
                if (!game_settings.cabinet) {
                    menu_state.item = menu_next_item(20, 15, menu_state.item, sound_test_items, ITEM_EXIT);
                    text_locate(22, 23);
                    text_printf("                       ");
                } else {
                    sound_test_command(COMMAND_BASE_SHAKER);
                }
            }
            if (menu_state.item != ITEM_EXIT && menu_state.item != ITEM_MUTE)
                sound_test_number_show(30, menu_state.item * 2 + 15, sound_test_number);
        }

        if (pads[0].pressed & PAD_TRIGGER) {
            const s32 *sounds = sound_test_lists[menu_state.item];

            sound_test_command(sounds[sound_test_number]);
        }

        if (keys & PAD_TEST) {
            if (menu_state.item == ITEM_EXIT) {
                sound_test_stop();
                return 1;
            }
            if (menu_state.item == ITEM_MUTE) {
                sound_test_mute_timer = DONE_TIME;
            } else {
                const s32 *sounds = sound_test_lists[menu_state.item];
                s32 command = sounds[++sound_test_number];

                if (command == SOUND_LIST_END) {
                    sound_test_number = 0;
                    command = sounds[0];
                }
                sound_test_stop();
                sound_test_command(command);
                sound_test_number_show(30, menu_state.item * 2 + 15, sound_test_number);
            }
        }

        if (sound_test_mute_timer) {
            output_port.bits |= OUTPUT_MUTE;
            text_highlight_on();
            text_locate(14, 23);
            text_printf("Done");
            text_highlight_off();
            sound_test_mute_timer--;
        } else {
            output_port.bits = 0;
            text_locate(14, 23);
            text_printf("    ");
        }
    }
    return 0;
}
