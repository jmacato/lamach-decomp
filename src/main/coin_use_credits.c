#include "coin.h"
#include "audit.h"

s32 coin_use_credits(u32 player, u32 credits)
{
    if (coin_state.free_play == 0) {
        if (coin_state.individual == 0)
            player = 0;
        if (player >= COUNT(coin_state.slot) || credits == -1) {
refuse:
            return -1;
        }
        if (coin_state.slot[player].credit < credits)
            goto refuse;
        coin_state.slot[player].credit -= credits;
        coin_state.slot[player].bonus_coins = 0;
        bookkeeping.credit[player] = coin_state.slot[player].credit;
        backup_save();
    }
    return 0;
}
