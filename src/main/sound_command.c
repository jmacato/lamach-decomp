#include "types.h"
#include "sound.h"

void sound_command(s32 command)
{
    sound_send((u16)command | 0xA00000);
}
