#include "audit.h"
#include "system.h"

/* in frames */
#define HOUR 207087
#define RANGES_MAX 20
#define COUNT_MAX 0xFFFF

#define BCD(digits) (((digits) >> 4) * 10 + ((digits) & 15))
#define COUNT_PLAY(count) \
    if ((count) != COUNT_MAX) \
        (count)++

s32 play_length_record(Time *start, Time *end)
{
    Time played;
    const u16 *limits;
    u32 ranges;
    u32 i;
    u32 first;
    u16 last;
    u16 seconds;
    s32 over;

    {
        Time from = *start, to = *end;

        played = time_subtract(to, from);
    }
    if (played.high != 0)
        return -1;

    if (played.low > bookkeeping.longest_game)
        bookkeeping.longest_game = played.low;
    if (played.low < bookkeeping.shortest_game || bookkeeping.shortest_game == 0)
        bookkeeping.shortest_game = played.low;
    if (bookkeeping.games < bookkeeping.games + 1)
        bookkeeping.games++;
    else
        bookkeeping.games = -1;
    bookkeeping.games_time = time_add(bookkeeping.games_time, played);

    limits = play_length_limits;
    ranges = *limits++;
    if (ranges > RANGES_MAX)
        ranges = RANGES_MAX;
    if (played.low >= HOUR) {
        COUNT_PLAY(play_length_histogram.count[ranges - 1]);
    } else {
        PlayLength clock;

        frames_to_time(played, &clock);
        seconds = BCD(clock.minutes) * 60 + BCD(clock.seconds);
        if (seconds < limits[0]) {
            backup_save();
            return -1;
        }
        first = ranges / 2;
        if (seconds >= limits[first]) {
            last = ranges - 1;
        } else {
            first = 0;
            last = ranges / 2 - 1;
        }

        over = 1;
        for (i = first; i < last; i++) {
            if (limits[i + 1] > seconds) {
                COUNT_PLAY(play_length_histogram.count[i]);
                over = 0;
                break;
            }
        }
        if (over) {
            COUNT_PLAY(play_length_histogram.count[last]);
        }
    }
    backup_save();
    return 0;
}
