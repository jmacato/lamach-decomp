#include "menu.h"
#include "pad.h"
#include "audit.h"
#include "system.h"
#include "text.h"

#define OVERFLOW_COUNT 0xFFFF
#define OVERFLOW_TOTAL -1
#define LABELS 12

enum { PAGE_TOTALS, PAGE_HISTOGRAM };

#define SET_TIME(time, frames) \
    (time).high = 0; \
    (time).low = (frames)
#define PRINT_TOTAL(total, fits) \
    if (fits) \
        text_printf("%u\n\n", total); \
    else \
        text_print("OVERFLOW\n\n")

const char *const bookkeeping_labels[] = {
    "COIN CHUTE #1\n\n", "COIN CHUTE #2\n\n", "TOTAL COINS\n\n", "COIN CREDITS\n\n",
    "SERVICE CREDITS\n\n", "TOTAL CREDITS\n\n", "NUMBER OF GAMES\n\n", "TOTAL TIME\n\n",
    "PLAY TIME\n\n", "AVERAGE PLAY TIME\n\n", "LONGEST PLAY TIME\n\n", "SHORTEST PLAY TIME\n\n",
};

void bookkeeping_histogram_draw(void)
{
    const u16 *limit;
    u16 *count;
    u16 ranges, from, to;
    u32 margin;
    u32 i;

    text_clear();
    limit = play_length_limits;
    ranges = *limit;
    margin = (20 - ranges) / 2 * 2;
    if (margin > 7)
        margin = 7;
    text_locate(24, margin / 2 + 2);
    text_print("BOOKKEEPING 2/2");
    text_locate(19, 46 - margin);
    text_print("PRESS TEST BUTTON TO EXIT");
    text_locate(34, margin + 4);
    text_print("TIME HISTOGRAM");
    text_locate(18, margin + 5);

    count = play_length_histogram.count;
    ranges--;
    limit++;
    from = *limit++;

    for (i = 0; i < ranges; i++) {
        to = *limit++;
        text_printf("%2dM%2dS ~ %2dM%2dS  ", from / 60, from % 60, (to - 1) / 60, (to - 1) % 60);
        if (*count != OVERFLOW_COUNT)
            text_printf("   %5d\n\n", *count);
        else
            text_print("OVERFLOW\n\n");
        count++;
        from = to;
    }

    text_printf(" OVER    %2dM%2dS  ", from / 60, from % 60);
    if (*count != OVERFLOW_COUNT)
        text_printf("   %5d\n\n", *count);
    else
        text_print("OVERFLOW\n\n");
}

void bookkeeping_values_draw(void)
{
    PlayLength clock, *shown;
    Time time, average;
    u32 total;

    text_locate(38, 10);
    total = bookkeeping.coins[0];
    PRINT_TOTAL(total, total != OVERFLOW_TOTAL);
    total = bookkeeping.coins[1];
    PRINT_TOTAL(total, total != OVERFLOW_TOTAL);
    total = bookkeeping.coins[0] + bookkeeping.coins[1];
    PRINT_TOTAL(total, total >= bookkeeping.coins[0]);
    total = bookkeeping.coin_credits;
    PRINT_TOTAL(total, total != OVERFLOW_TOTAL);
    total = bookkeeping.service_credits;
    PRINT_TOTAL(total, total != OVERFLOW_TOTAL);
    total = bookkeeping.coin_credits + bookkeeping.service_credits;
    PRINT_TOTAL(total, total >= bookkeeping.coin_credits);
    total = bookkeeping.games;
    PRINT_TOTAL(total, total != OVERFLOW_TOTAL);

    frames_to_time(bookkeeping.total_time, &clock);
    shown = &clock;
    text_locate(38, 24);
    text_printf("%1xD %2xH %2xM %2xS\n\n", byte_swap(shown->days), shown->hours, shown->minutes,
        shown->seconds);
    frames_to_time(bookkeeping.play_time, shown);
    text_printf("%1xD %2xH %2xM %2xS\n\n", byte_swap(shown->days), shown->hours, shown->minutes,
        shown->seconds);

    if (bookkeeping.games == 0) {
        clock.seconds = clock.minutes = clock.hours = 0;
    } else {
        SET_TIME(time, bookkeeping.games);
        average = time_divide(bookkeeping.games_time, time);
        frames_to_time(average, &clock);
    }

    text_printf("%2xH %2xM %2xS\n\n", clock.hours, clock.minutes, clock.seconds);

    SET_TIME(time, bookkeeping.longest_game);
    frames_to_time(time, &clock);
    text_printf("%2xH %2xM %2xS\n\n", clock.hours, clock.minutes, clock.seconds);

    if (bookkeeping.games == 0) {
        clock.seconds = clock.minutes = clock.hours = 0;
    } else {
        SET_TIME(time, bookkeeping.shortest_game);
        frames_to_time(time, &clock);
    }

    text_printf("%2xH %2xM %2xS\n\n", clock.hours, clock.minutes, clock.seconds);
}

s32 bookkeeping_page_run(s32 first)
{
    if (first) {
        menu_draw_list(18, 10, 255, bookkeeping_labels, LABELS);
        bookkeeping_values_draw();
        menu_draw_label(LABEL_BOOKKEEPING);
        menu_draw_label(LABEL_CONTINUE);
    } else if (system_pad.pressed & PAD_TEST) {
        Menu *menu = &menu_state;

        if (menu->item != PAGE_TOTALS)
            return 1;
        bookkeeping_histogram_draw();
        menu->item = PAGE_HISTOGRAM;
    }
    return 0;
}
