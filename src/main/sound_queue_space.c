#include "sound.h"

s32 sound_queue_space(void)
{
    return SOUND_COMMANDS - ((sound_queue.write - sound_queue.read) & (SOUND_COMMANDS - 1));
}
