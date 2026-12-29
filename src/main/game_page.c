#include "menu.h"
#include "pad.h"
#include "settings.h"
#include "tiles.h"
#include "game.h"
#include "text.h"

enum {
    ITEM_DIFFICULTY, ITEM_LIFE, ITEM_GUN_ACTION, ITEM_SOUND, ITEM_CABINET, ITEM_SHAKER, ITEM_EXIT,
    ITEMS
};

#define LIFE_MOST 6
#define LEVELS 8
#define LEVEL_STEP 32

/* Tiles of the bar: left and right half, on and off. */
#define BAR_ON_RIGHT COLORED_TILE(TILE_BAR, 0)
#define BAR_ON_LEFT COLORED_TILE(TILE_BAR, 1)
#define BAR_OFF_RIGHT COLORED_TILE(TILE_SIDE, 0)
#define BAR_OFF_LEFT COLORED_TILE(TILE_SIDE, 1)

const char *const game_page_items[] = {
    "GAME DIFFICULTY\n\n", "PLAYER LIFE\n\n", "GUN ACTION\n\n", "ADVERTISE SOUND\n\n",
    "CABINET TYPE\n\n", "BASE SHAKER\n\n", "EXIT",
};
const char *const game_page_scale[] = { "EASY            HARD" };
const u8 game_page_bar[] = {
    COLOR(0),
    TILE(TILE_TOP_CORNER), FILL(LEVELS * 2, TILE_TOP), SKIP(47),
    TILE(TILE_SIDE), SKIP(63),
    TILE(TILE_BOTTOM_CORNER), FILL(LEVELS * 2, TILE_BOTTOM),
    END,
};
const char *const game_page_gun_words[] = { "OFF", "ON " };
const char *const game_page_sound_words[] = { "OFF", "ON " };
const char *const game_page_cabinet_words[] = { "STANDERD    ", "DELUXE     " };
const char *const game_page_shaker_words[] = { "ON ", "OFF" };
const char *const game_page_versions[] = {
    "  JAPAN  VERSION  ", "   USA  VERSION   ", "  EXPORT VERSION  ", "AUSTRALIA  VERSION",
};

void game_page_draw_bar(void)
{
    font_expand(game_page_bar_tiles, TILE_PATTERN(TILE_BOTTOM), 6, 0, 0);
    font_expand_4_colors(assign_slider_bar_tiles, TILE_PATTERN(TILE_BAR), 2, 0, 0);
    SLIDER_COLOR = byte_swap(SLIDER_DARK_RED);
    SLIDER_COLOR_HIGH = byte_swap(SLIDER_DARK_RED);
    tiles_draw(game_page_bar, CELL(34, 13));
    text_locate(33, 12);
    text_print(game_page_scale[0]);
}

void game_page_draw_value(s8 item, s32 chosen)
{
    u32 i, level;

    text_set_highlight(chosen & 1);
    text_locate(35, item * 2 + 14);
    switch (item) {
    case ITEM_DIFFICULTY:
        level = game_settings.difficulty / LEVEL_STEP;
        for (i = 0; i <= level; i++) {
            tile_write(BAR_ON_RIGHT, CELL(i * 2 + 36, 14));
            tile_write(BAR_ON_LEFT, CELL(i * 2 + 35, 14));
        }
        for (; i < LEVELS; i++) {
            tile_write(BAR_OFF_RIGHT, CELL(i * 2 + 36, 14));
            tile_write(BAR_OFF_LEFT, CELL(i * 2 + 35, 14));
        }
        text_locate(52, 14);
        text_printf("%d  ", level + 1);
        break;
    case ITEM_LIFE:
        text_printf("%d  ", game_settings.life);
        break;
    case ITEM_GUN_ACTION:
        text_print(game_page_gun_words[game_settings.gun_action]);
        break;
    case ITEM_SOUND:
        text_print(game_page_sound_words[game_settings.sound]);
        break;
    case ITEM_CABINET:
        text_print(game_page_cabinet_words[game_settings.cabinet]);
        break;
    case ITEM_SHAKER:
        text_print(game_page_shaker_words[game_settings.shaker]);
        break;
    case ITEM_EXIT:
    default:
        break;
    }
    text_highlight_off();
}

s32 game_page(s32 first)
{
    s32 i;
    u16 keys;

    if (first) {
        menu_state.item = ITEM_EXIT;
        menu_draw_cursor(11, 14, ITEM_EXIT);
        menu_draw_list(13, 14, menu_state.item, game_page_items, ITEMS);
        game_page_draw_bar();
        for (i = 0; i < ITEMS; i++) {
            if (i != ITEM_SHAKER)
                game_page_draw_value(i, MENU_NORMAL);
        }
        if (game_settings.cabinet == CABINET_STANDARD) {
            game_settings.shaker = SHAKER_OFF;
            text_locate(13, 24);
            text_printf("           ");
        } else {
            game_page_draw_value(ITEM_SHAKER, MENU_NORMAL);
        }
        text_locate(21, 6);
        text_printf("%s", game_page_versions[game_settings.country - 1]);
        menu_draw_label(LABEL_GAME_ASSIGNMENTS);
        menu_draw_label(LABEL_SELECT);
    } else {
        keys = system_pad.pressed;
        if (keys & PAD_SERVICE) {
            game_page_draw_value(menu_state.item, MENU_NORMAL);
            menu_state.item = menu_next_item(11, 14, menu_state.item, game_page_items, ITEM_EXIT);
            if (menu_state.item == ITEM_SHAKER && game_settings.cabinet == CABINET_STANDARD) {
                menu_state.item = menu_next_item(11, 14, menu_state.item, game_page_items, ITEM_EXIT);
                text_locate(13, 24);
                text_printf("           ");
            }
            game_page_draw_value(menu_state.item, MENU_CHOSEN);
        }
        if (keys & PAD_TEST) {
            switch (menu_state.item) {
            case ITEM_DIFFICULTY:
                game_settings.difficulty += LEVEL_STEP;
                menu_state.changed = 1;
                break;
            case ITEM_LIFE:
                game_settings.life = (u8)(game_settings.life + 1) % (LIFE_MOST + 1);
                if (game_settings.life == 0)
                    game_settings.life++;
                menu_state.changed = 1;
                break;
            case ITEM_GUN_ACTION:
                game_settings.gun_action = (game_settings.gun_action + 1) & 1;
                menu_state.changed = 1;
                break;
            case ITEM_SOUND:
                game_settings.sound = (game_settings.sound + 1) & 1;
                menu_state.changed = 1;
                break;
            case ITEM_CABINET:
                game_settings.cabinet = (game_settings.cabinet + 1) & 1;
                menu_state.changed = 1;
                if (game_settings.cabinet == CABINET_STANDARD) {
                    text_locate(13, 24);
                    text_printf("           ");
                    text_locate(35, 24);
                    text_printf("    ");
                    game_settings.shaker = SHAKER_OFF;
                } else {
                    text_locate(13, 24);
                    text_printf("BASE SHAKER");
                    game_page_draw_value(ITEM_SHAKER, MENU_NORMAL);
                }
                break;
            case ITEM_SHAKER:
                game_settings.shaker = (game_settings.shaker + 1) & 1;
                menu_state.changed = 1;
                break;
            case ITEM_EXIT:
            default:
                return 1;
            }
            game_page_draw_value(menu_state.item, MENU_CHOSEN);
        }
    }
    return 0;
}
