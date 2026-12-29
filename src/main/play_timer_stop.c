#include "system.h"

/* Stops play timers. The last one adds the time of the game to the audit. */
s32 play_timer_stop(u32 count, PlayTimer *timer)
{
    s32 result = 0;

    if (count > PLAY_CHANNELS) {
        return -1;
    }
    if (coins_shared) {
        count = 1;
    }
    if (count > 1 && timer->channel != 0) {
        return -1;
    }

    while (count-- > 0) {
        s32 channel = timer->channel;

        if (((system_flags.channels >> channel) & 1) && system_flags.bit.play_running) {
            system_flags.channels &= ~(1 << channel);
            timer->state = PLAY_TIMER_STOPPED;
            play_length_record(timer->start, clock_now);
        } else {
            result = -1;
        }
        timer++;
    }

    if (result == 0 && (system_flags.channels & 15) == 0) {
        system_flags.bit.play_running = 0;
        {
            Time played;

            played = time_subtract(clock_now, play_start_time);
            bookkeeping.play_time = time_add(bookkeeping.play_time, played);
        }
        backup_save();
    }
    return result;
}
