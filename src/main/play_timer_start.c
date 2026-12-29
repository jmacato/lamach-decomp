#include "system.h"
#include "coin.h"

/* Takes the credits for the players, and starts their play timers. */
s32 play_timer_start(u32 count, PlayTimer *timer, u32 first)
{
    u32 i;
    u32 used;
    u32 channel;
    s32 result;
    PlayTimer *each;

    if (count > PLAY_CHANNELS || first > PLAY_CHANNELS - 1) {
        return -1;
    }
    if (coins_shared) {
        count = 1;
    }
    if (count > 1) {
        first = 0;
    }
    if (!system_flags.bit.play_running) {
        each = timer;
        for (i = 0; i < count; i++) {
            each->channel = first + i;
            each->state = PLAY_TIMER_READY;
            each++;
        }
    }

    channel = first;
    used = 0;
    for (i = 0; i < count; i++) {
        used |= system_flags.channels & (1 << channel);
        channel++;
    }
    if (used == 0) {
        result = coin_use_credits(first, coin_start_cost(count));
    } else {
        result = -1;
    }
    if (result != 0) {
        return result;
    }

    while (count-- > 0) {
        first = timer->channel;
        if (!system_flags.bit.play_running) {
            play_start_time = clock_now;
        }
        system_flags.channels |= (1 << first) | PLAY_RUNNING;
        timer->start = clock_now;
        timer->unused08 = 0;
        timer->state = PLAY_TIMER_RUNNING;
        timer++;
    }
}
