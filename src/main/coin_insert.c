#include "coin.h"
#include "audit.h"

extern u32 bookkeeping_coins[];

void coin_insert(s32 chute, s32 on)
{
    Slot *slot;
    s32 coins;
    s32 credits;
    s32 limit;

    if (on) {
        coin_state.service_count = 0;
        slot = &coin_state.slot[chute];
        if (coin_state.common || coin_state.free_play)
            coin_state.slot[0].meter_pulses++;
        else
            slot->meter_pulses++;
        if (coin_state.free_play == 0) {
            if (bookkeeping_coins[chute] < bookkeeping_coins[chute] + 1)
                bookkeeping_coins[chute]++;
            else
                bookkeeping_coins[chute] = -1;
            coins = slot->value;
            if (coin_state.individual == 0) {
                slot = coin_state.slot;
                chute = 0;
            }

            if (slot->bonus) {
                slot->bonus_coins += coins;
                while (slot->bonus_coins >= slot->bonus) {
                    slot->bonus_coins -= slot->bonus;
                    coins++;
                }
            }
            coins += slot->coins;
            credits = 0;
            while (coins >= slot->need) {
                coins -= slot->need;
                credits++;
            }

            limit = coin_state.limit;
            if (slot->credit < limit) {
                if (credits)
                    coin_event = COIN_EVENT_CREDIT;
                else
                    coin_event = COIN_EVENT_COIN;
            }
            slot->credit += credits;
            if (slot->credit >= limit) {
                credits -= slot->credit - limit;
                slot->credit = limit;
                slot->bonus_coins = 0;
                coins = 0;
            }
            slot->coins = coins;
            if (credits) {
                if (bookkeeping.coin_credits < bookkeeping.coin_credits + credits)
                    bookkeeping.coin_credits += credits;
                else
                    bookkeeping.coin_credits = -1;
                bookkeeping.credit[chute] = slot->credit;
            }
            backup_save();
        }
    }
}
