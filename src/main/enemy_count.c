#include "translate.h"
#include "boss.h"
#include "enemy.h"

s32 enemy_and_boss_count(s32 level)
{
    s32 count = enemy_count(level);

    count += boss_count(level);
    return count;
}

s32 always_ready(void)
{
    return 1;
}
