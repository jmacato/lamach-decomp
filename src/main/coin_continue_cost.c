#include "coin.h"

/* Credits to continue, or -1. */
s32 coin_continue_cost(u32 seats)
{
    s32 cost;

    if (seats > 4)
        return -1;
    if (coin_state.individual)
        return game_settings.cost[TO_CONTINUE];
    if (seats > 2) {
        cost = game_settings.cost[TO_CONTINUE];
        if (cost * 2 != game_settings.pair_cost[TO_CONTINUE])
            return -1;
        return cost * seats;
    }
    if (seats > 1)
        return game_settings.pair_cost[TO_CONTINUE];
    return game_settings.cost[TO_CONTINUE];
}
