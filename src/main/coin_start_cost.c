#include "coin.h"

/* Credits to start a game, or -1. */
s32 coin_start_cost(u32 seats)
{
    if (seats > 4)
        return -1;
    if (coin_state.individual)
        return game_settings.cost[TO_START];
    if (seats > 2) {
        if (game_settings.cost[TO_START] * 2 == game_settings.pair_cost[TO_START])
            return game_settings.cost[TO_START] * seats;
        return -1;
    }
    if (seats > 1)
        return game_settings.pair_cost[TO_START];
    return game_settings.cost[TO_START];
}
