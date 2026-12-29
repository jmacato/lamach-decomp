#include "coin.h"
#include "audit.h"

#define CREDIT_LIMIT 9
#define CREDIT_LIMIT_USA 24

void coin_init(s32 cold)
{
    s32 i;

    settings_load();
    backup_load();
    if ((coin_state.individual = game_settings.flags & CHUTES_INDIVIDUAL) == 0) {
        coin_state.slot[0].value = game_settings.value[0];
        coin_state.slot[1].value = game_settings.value[1];
        coin_state.slot[0].bonus = coin_state.slot[1].bonus = game_settings.bonus;
        coin_state.slot[0].need = coin_state.slot[1].need = game_settings.need;
        coin_state.slot[0].coins = coin_state.slot[0].bonus_coins = 0;
        coin_state.slot[0].credit = bookkeeping.credit[0];
    } else {
        for (i = 0; i < 2; i++) {
            coin_state.slot[i].value = game_settings.value[0];
            coin_state.slot[i].bonus = game_settings.bonus;
            coin_state.slot[i].need = game_settings.need;
            coin_state.slot[i].coins = coin_state.slot[i].bonus_coins = 0;
            coin_state.slot[i].credit = bookkeeping.credit[i];
        }
    }
    coin_update_mode();
    coin_state.limit = game_settings.country == USA ? CREDIT_LIMIT_USA : CREDIT_LIMIT;
    coin_state.service_timer = 0;
    coin_state.service_count = 0;
    coin_event = 0;
    if (cold == 1) {
        coin_state.slot[0].meter_timer = coin_state.slot[1].meter_timer = 0;
        coin_state.slot[0].meter_pulses = coin_state.slot[1].meter_pulses = 0;
    }
}
