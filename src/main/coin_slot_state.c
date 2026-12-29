#include "coin.h"

/* Free play, or the four bytes credit, coins, need, value. */
s32 coin_slot_state(s32 player)
{
    Coins *coins = &coin_state;
    s32 state = coins->free_play << 24;
    s32 slot;

    if (state)
        return state;
    slot = player;
    if (slot)
        slot = coins->individual ? slot : 0;
    return coin_state.slot[slot].credit << 24 | coin_state.slot[slot].coins << 16
        | coin_state.slot[slot].need << 8 | coin_state.slot[slot].value;
}
