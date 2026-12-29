#include "translate.h"
#include "menu.h"
#include "pad.h"
#include "audit.h"
#include "text.h"
#include "game.h"

#define COUNTS 31
#define LAST_COUNT 30
#define STAGES 3
#define LIFE_TIMES 15
#define HALF_MINUTE 1722.0

typedef struct {
    u16 continues[2][COUNTS];
    u16 lost[2][STAGES][LIFE_TIMES];
    u16 times[COUNTS][COUNTS];
    u16 results[STAGES][2];
} Book;

enum {
    BACKUP_BOOK = 3060,
    BACKUP_CHECK = 5298
};

enum {
    PAGE_CONTINUES,
    PAGE_LOST_1,
    PAGE_LOST_2,
    PAGE_TIMES_1,
    PAGE_TIMES_2,
    PAGE_TIMES_3,
    PAGE_TIMES_4
};

enum {
    ITEM_YES,
    ITEM_NO
};

extern s32 extend_book_cleared;
extern Book extend_book_counts;
extern s32 extend_book_continues;
extern s32 extend_book_two_players;
extern u16 extend_book_check;

void extend_book_clear(void)
{
    s32 i, j;

    for (i = 0; i < COUNTS; i++) {
        extend_book_counts.continues[0][i] = 0;
        extend_book_counts.continues[1][i] = 0;
    }
    for (i = 0; i < STAGES; i++)
        for (j = 0; j < LIFE_TIMES; j++) {
            extend_book_counts.lost[0][i][j] = 0;
            extend_book_counts.lost[1][i][j] = 0;
        }
    for (i = 0; i < COUNTS; i++)
        for (j = 0; j < 32; j++)
            extend_book_counts.times[i][j] = 0;
    for (i = 0; i < STAGES; i++) {
        extend_book_counts.results[i][0] = 0;
        extend_book_counts.results[i][1] = 0;
    }
}

void extend_book_save(void)
{
    backup_write(&extend_book_counts, BACKUP_BOOK, sizeof(Book));
    extend_book_check = crc16(&extend_book_counts, sizeof(Book), 0);
    backup_write(&extend_book_check, BACKUP_CHECK, sizeof(extend_book_check));
}

void extend_book_load(void)
{
    backup_read(BACKUP_BOOK, &extend_book_counts, sizeof(Book));
    backup_read(BACKUP_CHECK, &extend_book_check, sizeof(extend_book_check));
    if (extend_book_check != crc16(&extend_book_counts, sizeof(Book), 0)) {
        extend_book_clear();
        extend_book_save();
    }
}

void extend_book_init(void)
{
    extend_book_continues = 0;
    extend_book_two_players = 0;
    extend_book_load();
}

void extend_book_count_continue(void)
{
    extend_book_continues++;
}

void extend_book_count_lost_life(s32 players_playing, s32 stage, s32 time)
{
    extend_book_continues++;
    players_playing--;
    if (players_playing == 1)
        extend_book_two_players = players_playing;
    else
        players_playing = 0;

    if (stage == STAGE_LOS_ANGELES)
        stage = 0;
    else if (stage == STAGE_LAS_VEGAS)
        stage = 1;
    else if (stage == STAGE_YOSEMITE)
        stage = 2;
    else
        return;
    if (stage < 0)
        stage = 0;
    if (stage > 2)
        stage = 2;

    time /= HALF_MINUTE;
    if (time < 0)
        time = 0;
    if (time > LIFE_TIMES)
        time = LIFE_TIMES;

    extend_book_counts.lost[players_playing][stage][time]++;
}

void extend_book_count_mission(s32 stage, s32 complete)
{
    switch (stage) {
    case STAGE_LOS_ANGELES:
        stage = 0;
        break;
    case STAGE_LAS_VEGAS:
        stage = 1;
        break;
    case STAGE_YOSEMITE:
        stage = 2;
        break;
    default:
        return;
    }

    if (complete != 1)
        complete = 0;
    extend_book_counts.results[stage][complete]++;
}

void extend_book_count_game(s32 time)
{
    extend_book_continues--;
    if (extend_book_continues > LAST_COUNT)
        extend_book_continues = LAST_COUNT;
    if (extend_book_continues < 0)
        extend_book_continues = 0;
    extend_book_counts.continues[extend_book_two_players][extend_book_continues]++;

    time /= HALF_MINUTE;
    if (time < 0)
        time = 0;
    if (time > LAST_COUNT)
        time = LAST_COUNT;
    extend_book_counts.times[time][extend_book_continues]++;

    extend_book_continues = 0;
    extend_book_two_players = 0;
    extend_book_save();
}

#define SHOW_TIME(x, number) \
    text_locate(x, i + 8); \
    text_printf("%4d", extend_book_counts.times[i][column + number])

void extend_book_times_show(s32 column)
{
    s32 i;

    for (i = 0; i <= LAST_COUNT; i++) {
        text_set_highlight(i / 2 % 2);
        text_locate(2, i + 8);
        text_printf("%2dm%2ds -%2dm%2ds", i / 2, i % 2 * 30, (i + 1) / 2, (i + 1) % 2 * 30);
        SHOW_TIME(17, 0);
        SHOW_TIME(22, 1);
        SHOW_TIME(27, 2);
        SHOW_TIME(32, 3);
        SHOW_TIME(37, 4);
        SHOW_TIME(42, 5);
        SHOW_TIME(47, 6);
        if (column + 7 <= 29) {
            SHOW_TIME(52, 7);
        }
    }
    text_set_highlight(1);
    text_locate(2, 38);
    text_printf("   OVER 15m 0s");
    text_set_highlight(0);
}

#define SHOW_LOST(y) \
    text_set_highlight(i % LIFE_TIMES / 2 % 2); \
    text_locate(4, y + i / LIFE_TIMES); \
    text_printf("stage%d ", i / LIFE_TIMES + 1); \
    if (i % LIFE_TIMES != LIFE_TIMES - 1) \
        text_printf("%2dm%2ds -%2dm%2ds", i % LIFE_TIMES / 2, i % LIFE_TIMES % 2 * 30, \
            (i % LIFE_TIMES + 1) / 2, (i % LIFE_TIMES + 1) % 2 * 30); \
    text_locate(30, y + i / LIFE_TIMES); \
    text_printf("%5d", extend_book_counts.lost[0][i / LIFE_TIMES][i % LIFE_TIMES] \
        + extend_book_counts.lost[1][i / LIFE_TIMES][i % LIFE_TIMES]); \
    text_locate(41, y + i / LIFE_TIMES); \
    text_printf("%5d", extend_book_counts.lost[0][i / LIFE_TIMES][i % LIFE_TIMES]); \
    text_locate(52, y + i / LIFE_TIMES); \
    text_printf("%5d", extend_book_counts.lost[1][i / LIFE_TIMES][i % LIFE_TIMES])

#define SHOW_TIMES(title, counts, column) \
    text_locate(15, 4); \
    text_printf(title); \
    text_locate(1, 6); \
    text_printf("Continue count>"); \
    text_locate(17, 6); \
    text_printf(counts); \
    extend_book_times_show(column)

s32 extend_book_page_number = 0;

s32 extend_book_page(s32 start)
{
    s32 i;

    if (start) {
        extend_book_load();
        text_locate(21, 2);
        text_printf("EXTEND BOOKKEEPING  /7\n");
        extend_book_page_number = PAGE_CONTINUES;
        return 0;
    }
    if (system_pad.pressed & PAD_TEST) {
        for (i = 3; i < 60; i++) {
            text_locate(1, i);
            text_printf("                                                                                ");
        }
        extend_book_page_number++;
    }

    text_locate(40, 2);
    text_printf("%d", extend_book_page_number + 1);

    if (extend_book_page_number == PAGE_CONTINUES) {
        text_locate(26, 4);
        text_printf("CONTINUE COUNT\n");
        text_locate(23, 6);
        text_printf("Total     1Player    2Players");
        for (i = 0; i < COUNTS; i++) {
            text_set_highlight(i / 2 % 2);
            text_locate(14, i + 8);
            text_printf("%2d", i + 1);
            text_locate(22, i + 8);
            text_printf("%5d", extend_book_counts.continues[1][i] + extend_book_counts.continues[0][i]);
            text_locate(33, i + 8);
            text_printf("%5d", extend_book_counts.continues[0][i]);
            text_locate(44, i + 8);
            text_printf("%5d", extend_book_counts.continues[1][i]);
        }
        text_set_highlight(1);
        text_locate(11, 38);
        text_printf("OVER 30");
        text_set_highlight(0);
        menu_draw_label(LABEL_CONTINUE);
    } else if (extend_book_page_number == PAGE_LOST_1) {
        text_locate(24, 4);
        text_printf("LOST LIFE POINT\n");
        text_locate(31, 6);
        text_printf("Total     1Player    2players");
        for (i = 0; i < 30; i++) {
            SHOW_LOST(i + 8);
        }
        text_set_highlight(1);
        text_locate(11, 22);
        text_printf("    OVER 7m 0s");
        text_locate(11, 38);
        text_printf("    OVER 7m 0s");
        text_set_highlight(0);
        menu_draw_label(LABEL_CONTINUE);
    } else if (extend_book_page_number == PAGE_LOST_2) {
        text_locate(24, 4);
        text_printf("LOST LIFE POINT\n");
        text_locate(31, 6);
        text_printf("Total     1Player    2players");
        for (i = 30; i < 45; i++) {
            SHOW_LOST(i - 24);
        }
        text_set_highlight(1);
        text_locate(11, 22);
        text_printf("    OVER 7m 0s");
        text_set_highlight(0);
        text_locate(19, 25);
        text_printf("MISSION COMPLETE or FAILED");
        text_locate(27, 27);
        text_printf("COMPLETE       FAILED");
        for (i = 0; i < STAGES; i++) {
            text_locate(14, i + 29);
            text_printf("stage%d ", i + 1);
            text_locate(31, i + 29);
            text_printf("%d", extend_book_counts.results[i][1]);
            text_locate(45, i + 29);
            text_printf("%d", extend_book_counts.results[i][0]);
        }
        menu_draw_label(LABEL_CONTINUE);
    } else if (extend_book_page_number == PAGE_TIMES_1) {
        SHOW_TIMES("TOTAL TIME and CONTINUE COUNT 1/4\n", "  1    2    3    4    5    6    7    8  ", 0);
        menu_draw_label(LABEL_CONTINUE);
    } else if (extend_book_page_number == PAGE_TIMES_2) {
        SHOW_TIMES("TOTAL TIME and CONTINUE COUNT 2/4\n", "  9   10   11   12   13   14   15   16  ", 8);
        menu_draw_label(LABEL_CONTINUE);
    } else if (extend_book_page_number == PAGE_TIMES_3) {
        SHOW_TIMES("TOTAL TIME and CONTINUE COUNT 3/4\n", " 17   18   19   20   21   22   23   24  ", 16);
        menu_draw_label(LABEL_CONTINUE);
    } else if (extend_book_page_number == PAGE_TIMES_4) {
        SHOW_TIMES("TOTAL TIME and CONTINUE COUNT 4/4\n", " 25   26   27   28   29   30  over30", 24);
        menu_draw_label(LABEL_EXIT);
    } else {
        extend_book_page_number = 0;
        return 1;
    }
    return 0;
}

const Label extend_book_clear_label[] = {
    { 18, 8, 0, "EXTEND BACKUP DATA CLEAR\n" },
};
const char *const extend_book_clear_items[] = {
    "YES (CLEAR)\n\n", "NO  (CANCEL)\n\n",
};

s32 extend_book_clear_page(s32 start)
{
    if (start) {
        menu_state.item = ITEM_NO;
        labels_draw(extend_book_clear_label, 1);
        menu_draw_label(LABEL_SELECT);
        menu_draw_list(25, 14, menu_state.item, extend_book_clear_items, 2);
        menu_draw_cursor(23, 14, menu_state.item);
        extend_book_cleared = 0;
    } else {
        if (extend_book_cleared) {
            menu_draw_label(LABEL_EXIT);
            text_locate(25, 16);
            text_printf("COMPLETED       \n");
            return (system_pad.pressed & PAD_TEST) != 0;
        }
        if (system_pad.pressed & PAD_SERVICE)
            menu_state.item = menu_next_item(23, 14, menu_state.item, extend_book_clear_items, 1);
        if (system_pad.pressed & PAD_TEST) {
            if (menu_state.item == ITEM_NO)
                return 1;
            if (menu_state.item == ITEM_YES) {
                extend_book_clear();
                extend_book_save();
                extend_book_cleared = 1;
                text_locate(5, 43);
                text_printf("                                                                      ");
            }
        }
    }
    return 0;
}
