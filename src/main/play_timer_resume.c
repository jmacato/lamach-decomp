#include "system.h"
#include "coin.h"

/* Takes the credits to continue, and starts the play timers again. */
s32 play_timer_resume(u32 count, PlayTimer *timer)
{
    s32 channel;
    s32 first;
    s32 used;
    u32 i;
    s32 result;

    if (count > PLAY_CHANNELS) {
        return -1;
    }
    first = timer->channel;
    count = coins_shared ? 1 : count;
    if (count > 1 && first != 0) {
        return -1;
    }

    channel = first;
    used = 0;
    for (i = 0; i < count; i++) {
        used |= system_flags.channels & (1 << channel);
        channel++;
    }
    if (used == 0) {
        result = coin_use_credits(first, coin_continue_cost(count));
    } else {
        result = -1;
    }

    if (result == 0) {
        while (count-- > 0) {
            first = timer->channel;
            if (used == 0) {
                play_start_time = clock_now;
            }
            system_flags.channels |= (1 << first) | PLAY_RUNNING;
            timer->start = clock_now;
            timer->state = PLAY_TIMER_RESUMED;
            timer++;
        }
    }
    return result;
}
