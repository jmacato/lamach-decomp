#include "coin.h"
#include "audit.h"
#include "pad.h"

#define CHUTES 2
#define SERVICE_MOST 9
#define SERVICE_FRAMES 6

const s32 coin_chute_bits[] = { PAD_COIN1, PAD_COIN2 };

void coin_update(void)
{
    s32 coins = system_pad.released;
    s32 i;

    if (coin_state.free_play == 0) {
        if (system_pad.pressed & PAD_SERVICE)
            coin_state.service_timer = 0;
        if (system_pad.held & PAD_SERVICE) {
            if (coin_state.service_timer <= SERVICE_FRAMES)
                coin_state.service_timer++;
            if (coin_state.service_count < SERVICE_MOST) {
                if (coin_state.service_timer == SERVICE_FRAMES) {
                    u32 slots;
                    u32 added;
                    u32 slot;

                    coin_state.service_count++;
                    slots = coin_state.individual == 0 ? 1 : CHUTES;
                    added = 0;
                    for (slot = 0; slot < slots; slot++) {
                        coin_state.slot[slot].bonus_coins = 0;
                        if (coin_state.slot[slot].credit < coin_state.limit) {
                            added = 1;
                            bookkeeping.credit[slot] = ++coin_state.slot[slot].credit;
                            if (bookkeeping.service_credits < bookkeeping.service_credits + 1)
                                bookkeeping.service_credits++;
                            else
                                bookkeeping.service_credits = -1;
                            if (coin_state.slot[slot].credit < coin_state.limit)
                                continue;
                        }
                        coin_state.slot[slot].coins = 0;
                    }
                    if (added) {
                        coin_event = COIN_EVENT_CREDIT;
                        backup_save();
                    }
                }
            }
        }
    }
    if (coins & (PAD_COIN1 | PAD_COIN2)) {
        if (coin_state.individual == 0) {
            coin_insert(0, coins & PAD_COIN1);
            coin_insert(1, coins & PAD_COIN2);
        } else {
            for (i = 0; i < CHUTES; i++)
                coin_insert(i, coins & coin_chute_bits[i]);
        }
    }
}
