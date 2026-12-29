#include "audit.h"
#include "pad.h"
#include "coin.h"
#include "system.h"

void bookkeeping_update(void)
{
    if (!(system_flags.word & TEST_MODE)) {
        if (system_pad.pressed & PAD_TEST && system_flags.word & TEST_ALLOWED) {
            backup_save();
            system_flags.word |= TEST_REQUESTED;
        }
        coin_update();
        if (++clock_now.low == 0)
            clock_now.high++;
        if ((u8)++backup_frames == 0)
            backup_save();
    }
    coin_meters_update();
}
