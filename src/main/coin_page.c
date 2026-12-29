#include "coin.h"
#include "pad.h"
#include "audit.h"
#include "text.h"

#define PLURAL(n) ((n) > 1 ? 'S' : ' ')
#define LOCKED(item) ((coin_page_settings->flags & LOCK_ALL) >> (item) & 1)

/* Items of the coin page. Bit n of Settings.flags locks item n. */
enum { ITEM_CHUTES, ITEM_COST, ITEM_PAIR_COST, ITEM_RATE, ITEM_MANUAL, ITEM_EXIT, ITEMS };

/* Items of the manual setting page. */
enum { MANUAL_NEED, MANUAL_BONUS, MANUAL_CHUTE1, MANUAL_CHUTE2, MANUAL_EXIT };

/* Rows of coin_page_words. */
enum { WORD_CHUTE, WORD_CHUTE1, WORD_CHUTE2, WORD_FREE_PLAY, WORD_MANUAL };

#define EXAMPLES 6

typedef struct {
    u8 x, y;
    const char *text;
} Item;

/* The value of a coin in each chute, the coins for a bonus coin, and the coins for a credit. */
typedef struct {
    u8 value[2];
    u8 bonus;
    u8 need;
} CoinRate;

extern u8 coin_manual_active;
extern Settings *coin_page_settings;

extern void menu_draw_mark();

const Item coin_page_items[] = {
    { 16, 9, "COIN CHUTE TYPE" },
    { 16, 11, "CREDIT TO START       CREDIT\n\n       CONTINUE       CREDIT" },
    { 16, 15, "2 PLAYERS\n\nCREDIT TO START       CREDIT\n\n       CONTINUE       CREDIT" },
    { 16, 21, "COIN/CREDIT SETTING" },
    { 16, 35, "MANUAL SETTING" },
    { 16, 37, "EXIT" },
};
const Item coin_manual_items[] = {
    { 16, 12, "COIN TO CREDIT     COIN  1 CREDIT" },
    { 16, 15, "BONUS ADDER" },
    { 16, 18, "COIN CHUTE    MULTIPLIER\n\n                 1 COIN COUNTS AS   COIN " },
    { 16, 23, "COIN CHUTE #2 MULTIPLIER\n\n                 1 COIN COUNTS AS   COIN " },
    { 16, 29, "EXIT" },
};
const char *const coin_chute_types[] = { "COMMN     ", "INDIVIDUAL" };
const char *const coin_page_words[] = {
    "COIN CHUTE", " #1", " #2", "FREE PLAY         ", "MANUAL SET        ", " COIN     CREDIT  ",
};
const u8 coin_credit_pairs[][2] = {
    { 1, 1 }, { 2, 1 }, { 3, 1 }, { 3, 2 }, { 4, 1 }, { 4, 2 }, { 4, 3 },
    { 5, 1 }, { 5, 2 }, { 5, 3 }, { 5, 4 },
};
const CoinRate coin_rates[FREE_PLAY + 1] = {
    { { 1, 1 }, 0, 1 },
    { { 2, 1 }, 0, 1 },
    { { 3, 1 }, 0, 1 },
    { { 4, 1 }, 0, 1 },
    { { 5, 1 }, 0, 1 },
    { { 2, 2 }, 0, 1 },
    { { 5, 2 }, 0, 1 },
    { { 3, 3 }, 0, 1 },
    { { 4, 4 }, 0, 1 },
    { { 5, 5 }, 0, 1 },
    { { 6, 6 }, 0, 1 },
    { { 1, 1 }, 0, 2 },
    { { 2, 1 }, 0, 2 },
    { { 4, 1 }, 0, 2 },
    { { 1, 1 }, 2, 1 },
    { { 2, 1 }, 2, 1 },
    { { 1, 1 }, 0, 3 },
    { { 1, 1 }, 0, 4 },
    { { 1, 1 }, 4, 1 },
    { { 4, 1 }, 4, 1 },
    { { 1, 1 }, 0, 5 },
    { { 5, 1 }, 5, 3 },
    { { 1, 1 }, 5, 2 },
    { { 5, 1 }, 5, 2 },
    { { 1, 1 }, 5, 1 },
    { { 5, 1 }, 5, 1 },
    { { 1, 1 }, 0, 1 },
};
const u8 coin_page_examples[2][FREE_PLAY + 1][EXAMPLES] = {
    {
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 2, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 2, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 3, 0, 0, 0, 0, 0 },
        { 4, 0, 0, 0, 0, 0 },
        { 1, 2, 3, 4, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 5, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 2, 4, 5, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 2, 3, 4, 5, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0 },
    },
    {
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 1, 0, 0, 0, 0, 0 },
        { 2, 0, 0, 0, 0, 0 },
        { 2, 0, 0, 0, 0, 0 },
        { 2, 0, 0, 0, 0, 0 },
        { 1, 2, 0, 0, 0, 0 },
        { 1, 2, 0, 0, 0, 0 },
        { 3, 0, 0, 0, 0, 0 },
        { 4, 0, 0, 0, 0, 0 },
        { 1, 2, 3, 4, 0, 0 },
        { 1, 2, 3, 4, 0, 0 },
        { 5, 0, 0, 0, 0, 0 },
        { 3, 5, 0, 0, 0, 0 },
        { 2, 4, 5, 0, 0, 0 },
        { 2, 4, 5, 0, 0, 0 },
        { 1, 2, 3, 4, 5, 0 },
        { 1, 2, 3, 4, 5, 0 },
        { 0, 0, 0, 0, 0, 0 },
    }
};
const u8 coin_rate_individual[FREE_PLAY + 1] = {
    1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 1, 0, 1, 0, 1, 0, 1, 0, 1,
};

void coin_page_draw_rates(s32 chute)
{
    u8 i, coins, credits;

    for (i = 0; i < EXAMPLES; i++) {
        coins = coin_page_examples[chute][coin_page_settings->coinage][i];
        if (coins) {
            credits = coins * coin_state.slot[chute].value;
            if (coin_state.slot[chute].bonus)
                credits += credits / coin_state.slot[chute].bonus;
            credits /= coin_state.slot[chute].need;
            text_printf("%1d COIN%c  %1d CREDIT%c\n", coins, PLURAL(coins), credits, PLURAL(credits));
        } else {
            text_printf("                        \n");
        }
    }
}

void coin_page_draw_setting(void)
{
    s32 i;

    if (coin_page_settings->coinage != MANUAL_RATE) {
        text_locate(coin_page_items[ITEM_RATE].x + 20, coin_page_items[ITEM_RATE].y);
        text_printf("#%d ", coin_page_settings->coinage + 1);
    }
    if (coin_state.individual == 0) {
        text_locate(20, 23);
        text_print(coin_page_words[WORD_CHUTE]);
        text_print(coin_page_words[WORD_CHUTE1]);
        text_locate(20, 29);
        text_print(coin_page_words[WORD_CHUTE]);
        text_print(coin_page_words[WORD_CHUTE2]);
        if (coin_page_settings->coinage != MANUAL_RATE) {
            if (coin_state.free_play) {
                text_locate(36, 23);
                text_print(coin_page_words[WORD_FREE_PLAY]);
                for (i = 0; i < EXAMPLES - 1; i++)
                    text_print("\n                   ");
                text_locate(36, 29);
                text_print(coin_page_words[WORD_FREE_PLAY]);
                for (i = 0; i < EXAMPLES - 1; i++)
                    text_print("\n                   ");
            } else {
                text_locate(36, 23);
                coin_page_draw_rates(0);
                text_locate(36, 29);
                coin_page_draw_rates(1);
            }
        } else {
            text_locate(36, 23);
            text_print(coin_page_words[WORD_MANUAL]);
            for (i = 0; i < EXAMPLES - 1; i++)
                text_print("\n                   ");
            text_locate(36, 29);
            text_print(coin_page_words[WORD_MANUAL]);
            for (i = 0; i < EXAMPLES - 1; i++)
                text_print("\n                   ");
        }
    } else {
        text_locate(20, 23);
        text_print(coin_page_words[WORD_CHUTE]);
        text_print("     ");
        text_locate(20, 29);
        for (i = 0; i < EXAMPLES; i++)
            text_print("                                  \n");
        if (coin_page_settings->coinage != MANUAL_RATE) {
            if (coin_state.free_play) {
                text_locate(36, 23);
                text_print(coin_page_words[WORD_FREE_PLAY]);
                for (i = 0; i < EXAMPLES - 1; i++)
                    text_print("\n                   ");
            } else {
                text_locate(36, 23);
                coin_page_draw_rates(0);
            }
        } else {
            text_locate(36, 23);
            text_print(coin_page_words[WORD_MANUAL]);
            for (i = 0; i < EXAMPLES - 1; i++)
                text_print("\n                   ");
        }
    }
}

void coin_update_mode(void)
{
    coin_state.common = 1;
    if (coin_state.individual == 0 && game_settings.value[0] != game_settings.value[1])
        coin_state.common = 0;
    coin_state.free_play = game_settings.coinage == FREE_PLAY ? 0xFF : 0;
}

void coin_page_apply_rate(u8 rate)
{
    s32 i;

    if (rate > FREE_PLAY)
        rate = 0;
    if (coin_state.individual == 0) {
        coin_page_settings->value[0] = coin_state.slot[0].value = coin_rates[rate].value[0];
        coin_page_settings->value[1] = coin_state.slot[1].value = coin_rates[rate].value[1];
        coin_page_settings->bonus = coin_state.slot[0].bonus = coin_state.slot[1].bonus =
            coin_rates[rate].bonus;
        coin_page_settings->need = coin_state.slot[0].need = coin_state.slot[1].need =
            coin_rates[rate].need;
    } else {
        while (coin_rate_individual[rate] == 0) {
            rate++;
            if (rate > FREE_PLAY)
                rate = 0;
        }
        coin_page_settings->value[0] = coin_rates[rate].value[0];
        coin_page_settings->bonus = coin_rates[rate].bonus;
        coin_page_settings->need = coin_rates[rate].need;
        for (i = 0; i < 2; i++) {
            coin_state.slot[i].value = coin_page_settings->value[0];
            coin_state.slot[i].bonus = coin_page_settings->bonus;
            coin_state.slot[i].need = coin_page_settings->need;
        }
    }
    coin_page_settings->coinage = rate;
    coin_update_mode();
}

void coin_page_draw_label(u8 number, u8 color)
{
    const Item *item;

    if (!LOCKED(number)) {
        item = &coin_page_items[number];
        if (number == ITEM_MANUAL && coin_state.free_play) {
            text_locate(item->x, item->y);
            text_print("               ");
            return;
        }
        if (number == ITEM_PAIR_COST && coin_state.individual) {
            text_locate(item->x, item->y);
            text_erase("2 PLAYERS\n\nCREDIT TO START       CREDIT\n\n       CONTINUE       CREDIT");
            return;
        }
        text_set_highlight(color);
        text_locate(item->x, item->y);
        text_print(item->text);
        text_set_highlight(MENU_NORMAL);
    }
}

void coin_page_draw_value(u8 item, u8 color)
{
    if (!LOCKED(item)) {
        text_set_highlight(color);
        switch (item) {
        case ITEM_CHUTES:
            text_locate(coin_page_items[item].x + 20, coin_page_items[item].y);
            text_print(coin_chute_types[coin_state.individual >> 7]);
            break;
        case ITEM_COST: {
            s32 x = coin_page_items[item].x;
            s32 y = coin_page_items[item].y;

            text_locate(x + 20, y);
            text_printf("%d", coin_page_settings->cost[TO_START]);
            text_print("\n\n");
            text_printf("%d", coin_page_settings->cost[TO_CONTINUE]);
            text_locate(x + 28, y);
            text_printf("%c\n\n", PLURAL(coin_page_settings->cost[TO_START]));
            text_printf("%c", PLURAL(coin_page_settings->cost[TO_CONTINUE]));
            break;
        }
        case ITEM_PAIR_COST:
            if (coin_state.individual) {
                s32 x = coin_page_items[item].x;
                s32 y = coin_page_items[item].y + 2;

                text_locate(x + 20, y);
                text_erase(" \n\n ");
                text_locate(x + 28, y);
                text_erase(" \n\n ");
            } else {
                s32 x = coin_page_items[item].x;
                s32 y = coin_page_items[item].y + 2;

                text_locate(x + 20, y);
                text_printf("%d", coin_page_settings->pair_cost[TO_START]);
                text_print("\n\n");
                text_printf("%d", coin_page_settings->pair_cost[TO_CONTINUE]);
                text_locate(x + 28, y);
                text_printf("%c\n\n", PLURAL(coin_page_settings->pair_cost[TO_START]));
                text_printf("%c", PLURAL(coin_page_settings->pair_cost[TO_CONTINUE]));
            }
            break;
        case ITEM_RATE:
            coin_page_draw_setting();
            coin_page_draw_label(ITEM_MANUAL, MENU_NORMAL);
            break;
        case ITEM_MANUAL:
        case ITEM_EXIT:
            break;
        }
        text_set_highlight(MENU_NORMAL);
    }
}

void coin_manual_draw_value(u8 item, u8 color)
{
    text_set_highlight(color);
    switch (item) {
    case MANUAL_NEED: {
        s32 x = coin_manual_items[item].x;
        s32 y = coin_manual_items[item].y;

        text_locate(x + 17, y);
        text_printf("%d", coin_page_settings->need);
        text_locate(x + 23, y);
        text_printf("%c", PLURAL(coin_page_settings->need));
        break;
    }
    case MANUAL_BONUS:
        text_locate(coin_manual_items[item].x + 17, coin_manual_items[item].y);
        if (coin_page_settings->bonus == 0)
            text_print("NO BONUS ADDER            ");
        else
            text_printf("%d COINS GIVE 1 EXTRA COIN", coin_page_settings->bonus);
        break;
    case MANUAL_CHUTE1: {
        s32 x = coin_manual_items[item].x;
        s32 y = coin_manual_items[item].y + 2;

        text_locate(x + 34, y);
        text_printf("%d", coin_page_settings->value[0]);
        text_locate(x + 40, y);
        text_printf("%c", PLURAL(coin_page_settings->value[0]));
        break;
    }
    case MANUAL_CHUTE2:
        if (coin_state.individual != CHUTES_INDIVIDUAL) {
            s32 x = coin_manual_items[item].x;
            s32 y = coin_manual_items[item].y + 2;

            text_locate(x + 34, y);
            text_printf("%d", coin_page_settings->value[1]);
            text_locate(x + 40, y);
            text_printf("%c", PLURAL(coin_page_settings->value[1]));
        }
        break;
    case MANUAL_EXIT:
        break;
    }
    text_set_highlight(MENU_NORMAL);
}

void coin_manual_draw_label(u8 number, u8 color)
{
    const Item *item;

    if (number == MANUAL_CHUTE2 && coin_state.individual == CHUTES_INDIVIDUAL)
        return;
    item = &coin_manual_items[number];
    text_set_highlight(color);
    text_locate(item->x, item->y);
    text_print(item->text);
    if (number == MANUAL_CHUTE1 && coin_state.individual == 0) {
        text_locate(item->x + 11, item->y);
        text_print("#1");
    }
    text_set_highlight(MENU_NORMAL);
}

void coin_manual_open(void)
{
    s32 i;

    text_clear();
    menu_state.item = MANUAL_EXIT;
    coin_manual_active = 1;
    menu_draw_label(LABEL_COIN_ASSIGNMENTS);
    menu_draw_label(LABEL_MANUAL_SETTING);
    menu_draw_label(LABEL_SELECT);
    for (i = 0; i < MANUAL_EXIT; i++) {
        coin_manual_draw_label(i, MENU_NORMAL);
        coin_manual_draw_value(i, MENU_NORMAL);
    }
    menu_draw_cursor(coin_manual_items[menu_state.item].x - 2, coin_manual_items[menu_state.item].y, 0);
    coin_manual_draw_label(menu_state.item, MENU_CHOSEN);
}

void coin_page_open(void)
{
    s32 i;

    text_clear();
    coin_manual_active = 0;
    menu_draw_label(LABEL_COIN_ASSIGNMENTS);
    menu_draw_label(LABEL_SELECT);
    menu_draw_cursor(coin_page_items[menu_state.item].x - 2, coin_page_items[menu_state.item].y, 0);
    for (i = 0; i < ITEMS; i++) {
        coin_page_draw_label(i, MENU_NORMAL);
        coin_page_draw_value(i, MENU_NORMAL);
    }
    coin_page_draw_label(menu_state.item, MENU_CHOSEN);
}

s32 coin_manual_run(void)
{
    s32 pressed = system_pad.pressed;
    s32 changed = 0;
    s32 i;

    if (pressed & PAD_SERVICE) {
        menu_draw_mark(coin_manual_items[menu_state.item].x - 2, coin_manual_items[menu_state.item].y,
            0, ' ');
        coin_manual_draw_label(menu_state.item, MENU_NORMAL);
        coin_manual_draw_value(menu_state.item, MENU_NORMAL);

        menu_state.item++;
        if (menu_state.item > MANUAL_EXIT)
            menu_state.item = 0;
        if (menu_state.item == MANUAL_CHUTE2 && coin_state.individual == CHUTES_INDIVIDUAL)
            menu_state.item++;

        menu_draw_cursor(coin_manual_items[menu_state.item].x - 2, coin_manual_items[menu_state.item].y, 0);
        coin_manual_draw_label(menu_state.item, MENU_CHOSEN);
        coin_manual_draw_value(menu_state.item, MENU_CHOSEN);
    }

    if (pressed & PAD_TEST) {
        switch (menu_state.item) {
        case MANUAL_NEED:
            changed = 1;
            if (++coin_page_settings->need > 9)
                coin_page_settings->need = 1;
            if (coin_state.individual == 0) {
                coin_state.slot[0].need = coin_state.slot[1].need = coin_page_settings->need;
            } else {
                for (i = 0; i < 2; i++)
                    coin_state.slot[i].need = coin_page_settings->need;
            }
            break;
        case MANUAL_BONUS:
            changed = 1;
            if (++coin_page_settings->bonus > 9)
                coin_page_settings->bonus = 0;
            if (coin_page_settings->bonus == 1)
                coin_page_settings->bonus++;
            if (coin_state.individual == 0) {
                coin_state.slot[0].bonus = coin_state.slot[1].bonus = coin_page_settings->bonus;
            } else {
                for (i = 0; i < 2; i++)
                    coin_state.slot[i].bonus = coin_page_settings->bonus;
            }
            break;
        case MANUAL_CHUTE1:
            changed = 1;
            if (++coin_page_settings->value[0] > 9)
                coin_page_settings->value[0] = 1;
            if (coin_state.individual == 0) {
                coin_state.slot[0].value = coin_page_settings->value[0];
            } else {
                for (i = 0; i < 2; i++)
                    coin_state.slot[i].value = coin_page_settings->value[0];
            }
            break;
        case MANUAL_CHUTE2:
            changed = 1;
            if (++coin_page_settings->value[1] > 9)
                coin_page_settings->value[1] = 1;
            coin_state.slot[1].value = coin_page_settings->value[1];
            break;
        case MANUAL_EXIT:
        default:
            menu_state.item = ITEM_MANUAL;
            coin_page_open();
            return 0;
        }
        coin_manual_draw_value(menu_state.item, MENU_CHOSEN);
    }

    if (changed) {
        coin_page_settings->coinage = MANUAL_RATE;
        menu_state.changed = 1;
        coin_state.common = 1;
        if (coin_state.individual == 0 && game_settings.value[0] != game_settings.value[1])
            coin_state.common = 0;
    }
    return 0;
}

s32 coin_page_run(void)
{
    s32 pressed = system_pad.pressed;
    u8 old;

    if (pressed & PAD_SERVICE) {
        menu_draw_mark(coin_page_items[menu_state.item].x - 2, coin_page_items[menu_state.item].y,
            0, ' ');
        coin_page_draw_label(menu_state.item, MENU_NORMAL);
        coin_page_draw_value(menu_state.item, MENU_NORMAL);

        if (++menu_state.item > ITEM_EXIT)
            menu_state.item = 0;
        if (menu_state.item == ITEM_PAIR_COST && coin_state.individual)
            menu_state.item = ITEM_RATE;
        if (menu_state.item == ITEM_MANUAL && coin_state.free_play)
            menu_state.item = ITEM_EXIT;
        while (LOCKED(menu_state.item))
            menu_state.item++;

        menu_draw_cursor(coin_page_items[menu_state.item].x - 2, coin_page_items[menu_state.item].y, 0);
        coin_page_draw_label(menu_state.item, MENU_CHOSEN);
        coin_page_draw_value(menu_state.item, MENU_CHOSEN);
    }

    if (pressed & PAD_TEST) {
        switch (menu_state.item) {
        case ITEM_CHUTES:
            old = coin_page_settings->flags;
            coin_page_settings->flags &= ~CHUTES_INDIVIDUAL;
            coin_page_settings->flags |= ~old & CHUTES_INDIVIDUAL;
            coin_state.individual = coin_page_settings->flags & CHUTES_INDIVIDUAL;
            menu_state.changed = 1;
            coin_page_apply_rate(0);
            coin_page_draw_value(ITEM_RATE, MENU_NORMAL);
            coin_page_draw_label(ITEM_PAIR_COST, MENU_NORMAL);
            coin_page_draw_value(ITEM_PAIR_COST, MENU_NORMAL);
            coin_page_draw_value(menu_state.item, MENU_CHOSEN);
            break;
        case ITEM_COST:
            if (++coin_page_settings->cost[TO_CONTINUE] >= coin_page_settings->cost[TO_START]) {
                coin_page_settings->cost[TO_CONTINUE] = 1;
                if (++coin_page_settings->cost[TO_START] > coin_page_settings->limit)
                    coin_page_settings->cost[TO_START] = 1;
            }
            if (coin_page_settings->flags & LOCK_PAIR_COST) {
                coin_page_settings->pair_cost[TO_START] = coin_page_settings->cost[TO_START] * 2;
                coin_page_settings->pair_cost[TO_CONTINUE] = coin_page_settings->cost[TO_CONTINUE] * 2;
            }
            menu_state.changed = 1;
            coin_page_draw_value(menu_state.item, MENU_CHOSEN);
            break;
        case ITEM_PAIR_COST:
            if (++coin_page_settings->pair_cost[TO_CONTINUE] > coin_page_settings->pair_cost[TO_START]) {
                coin_page_settings->pair_cost[TO_CONTINUE] = 1;
                if (++coin_page_settings->pair_cost[TO_START] > coin_page_settings->limit)
                    coin_page_settings->pair_cost[TO_START] = 1;
            }
            menu_state.changed = 1;
            coin_page_draw_value(menu_state.item, MENU_CHOSEN);
            break;
        case ITEM_RATE:
            coin_page_apply_rate(++coin_page_settings->coinage);
            menu_state.changed = 1;
            coin_page_draw_value(menu_state.item, MENU_CHOSEN);
            break;
        case ITEM_MANUAL:
            coin_manual_open();
            break;
        case ITEM_EXIT:
        default:
            if (menu_state.changed == 1)
                bookkeeping_clear();
            return 1;
        }
    }
    return 0;
}

s32 coin_page(s32 init)
{
    if (init) {
        coin_page_settings = &game_settings;
        menu_state.item = ITEM_EXIT;
        coin_page_open();
        return 0;
    }
    if (coin_manual_active == 0)
        return coin_page_run();
    return coin_manual_run();
}
