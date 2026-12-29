#include "menu.h"
#include "settings.h"
#include "pad.h"
#include "audit.h"
#include "text.h"

#define COUNTRIES 6

const char *const country_names[] = {
    "ALLWORLD ", "JAPAN    ", "USA      ", "EXPORT   ", "AUSTRALIA", "KOREA    ",
};

s32 country_page(s32 first)
{
    u8 *country;
    s32 i;

    if (first) {
        menu_state.item = 0;
        text_clear();
        menu_draw_label(LABEL_SELECT_TO_EXIT);
        menu_draw_label(LABEL_COUNTRY_SELECT);
        text_highlight_on();
        text_locate(21, 16);
        text_printf("COUNTRY CODE    %s", country_names[game_settings.country]);
        text_highlight_off();
    } else {
        if (system_pad.pressed & PAD_SERVICE) {
            menu_state.item = 1;
            country = &game_settings.country;
            for (i = 0; i < COUNTRIES + 1; i++) {
                if (++*country > KOREA)
                    *country = ALLWORLD;
                if (countries_allowed >> *country & 1)
                    break;
            }
            if (i == COUNTRIES + 1)
                *country = JAPAN;
            text_highlight_on();
            text_locate(37, 16);
            text_printf("%s", country_names[*country]);
            text_highlight_off();
        }
        if (system_pad.pressed & PAD_TEST) {
            if (menu_state.item) {
                bookkeeping_clear();
                menu_state.changed = 1;
            }
            menu_state.current = test_menu_count - 1;
            return 1;
        }
    }
    return 0;
}

const char *setup_difficulty_text[] = { "GAME DIFFICULTY" };
const char *setup_sound_text[] = { "ADVERTISE SOUND", "OFF", "ON ", 0 };
const char *setup_cabinet_text[] = {
    "CABINET TYPE", "ASTRO CITY ", "VERSUS CITY", "UPRIGHT    ", "DELUXE     ", 0,
};
const char *setup_link_text[] = { "COMMUNICATION MODE", "MASTER   ", "SLAVE    ", "SATELLITE", "NO LINK  ", 0 };
const char *setup_exit_text[] = { "EXIT" };
MenuItem assign_items[] = {
    { 0x02000B0E, setup_difficulty_text, assign_difficulty_show, 0, 0 },
    { 0x01000002, setup_sound_text, assign_list_show, &game_settings.sound, 1 },
    { 0x01000002, setup_cabinet_text, assign_list_show, &game_settings.cabinet, 1 },
    { 0x01000002, setup_link_text, assign_list_show, &game_settings.link, 1 },
    { 0x01000003, setup_exit_text, assign_exit_show, 0, 0 },
};
