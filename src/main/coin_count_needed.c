#include "coin.h"

/* Number of coins until the player has these credits. */
s32 coin_count_needed(u32 player, u32 credits)
{
    Coins *coins;
    Slot *slot;
    Slot now;
    u32 value;
    u32 sum;
    s32 count;

    if (player >= COUNT(coin_state.slot))
        player = 0;
    coins = &coin_state;
    slot = &coins->slot[player];
    value = slot->value;
    if (coin_state.individual)
        now = *slot;
    else
        now = coin_state.slot[0];
    for (count = 0; now.credit < credits; ) {
        count++;
        sum = value;
        if (now.bonus) {
            now.bonus_coins += sum;
            while (now.bonus_coins >= now.bonus) {
                now.bonus_coins -= now.bonus;
                sum++;
            }
        }
        sum += now.coins;
        while (sum >= now.need) {
            sum -= now.need;
            now.credit++;
        }
        now.coins = sum;
    }
    return count;
}
