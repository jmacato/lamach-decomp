#ifndef MENU_H
#define MENU_H

#include "types.h"
#include "system.h"

/* Text colors of the test pages. */
enum { MENU_NORMAL, MENU_CHOSEN };

/* Rows of menu_labels. */
enum {
    LABEL_CONTINUE, LABEL_EXIT, LABEL_CRT_TEST, LABEL_COMPLETED, LABEL_TEST_MENU,
    LABEL_SELECT, LABEL_SELECT_TO_EXIT, LABEL_TESTING, LABEL_SOUND_TEST, LABEL_GAME_ASSIGNMENTS,
    LABEL_COIN_ASSIGNMENTS, LABEL_MANUAL_SETTING, LABEL_BOOKKEEPING, LABEL_MEMORY_TEST, LABEL_BACKUP_CLEAR,
    LABEL_EXIT_TEST_MODE, LABEL_EEPROM_WORN, LABEL_COUNTRY_SELECT, LABEL_TWO_BUTTONS_EXIT
};

typedef struct {
    u8 current, item, choice, changed;
    u16 timer;
} Menu;

typedef struct {
    u8 x, y, color;
    const char *text;
} Label;

/* The first parameter of MenuItem.show. */
enum { MODE_SHOW, MODE_CHANGE };

typedef struct {
    u32 place;
    const char **text;
    void (*show)();
    union {
        u8 *byte;
        u16 *half;
        s32 *word;
    } value;
    u32 size;
} MenuItem;

/* The slider of the game difficulty: its tiles in two colors, and the color of its frame. */
enum {
    TILE_TOP = 2,
    TILE_BOTTOM = 0x80, TILE_SIDE, TILE_TOP_CORNER, TILE_BOTTOM_CORNER = 0x84,
    TILE_BAR = 0x86
};
#define COLORED_TILE(tile, color) ((tile) >> 1 << 8 | ((tile) & 1) << 7 | (color) << 6)
#define SLIDER_COLOR (((s32 *)PALETTE)[66])
#define SLIDER_COLOR_HIGH (((s32 *)PALETTE_HIGH)[66])
#define SLIDER_DARK_RED 20

extern Menu menu_state;
extern MenuItem assign_items[];
extern const char *const test_menu_items[];
extern const Label menu_labels[];

extern void menu_draw_cursor(s32 x, s32 y, u8 item);
extern u8 menu_next_item(s32 x, s32 y, u8 item, const char *const *list, u32 last);
extern void label_draw(const Label *label);
extern void labels_draw(const Label *label, s32 count);
extern void menu_draw_label(s32 id);
extern void label_erase(const Label *label);
extern void menu_draw_list(s32 x, s32 y, s32 chosen, const char *const *list, u32 count);
extern void test_menu_draw(s32 item);

extern u16 country_page_code;
extern s32 test_menu_count;
extern const u16 assign_slider_bar_tiles[];
extern s32 line_models[];
extern s32 assign_item_x;
extern s32 assign_item_y;
extern s32 assign_value_x;

extern void test_mode_leave(void);

extern s32 country_page(s32 first);

extern void assign_difficulty_show(s32 mode, s32 item);

extern void gamma_editor_init();
extern void gamma_editor_run(void);

extern void assign_exit_show(s32 mode, s32 item);

extern void assign_item_locate(s8 item);

extern void coin_update_mode(void);
extern s32 coin_page(s32 init);

extern s32 game_page(s32 first);

extern s32 input_test(s32 first);

extern void ram_test_run(void);

extern s32 memory_test(s32 first);

extern void crt_test_draw_bars(void);

extern s32 crt_test(s32 first);

extern s32 aim_set_run(s32 first);

extern void test_select_start();
extern s32 test_select_update();
extern s32 test_select_end();

extern void place_editor_clear(void);

extern s32 sound_test_page(s32 start);

extern s32 output_test_page(s32 start);

extern s32 backup_clear_page_run(s32 first);

extern s32 bookkeeping_page_run(s32 first);

extern s32 test_exit_page_run(s32 first);

extern void assign_list_show(s32 mode, s32 item);
#endif
