#include "sound.h"
#include "special.h"

s32 sound_port_read(void)
{
    s32 byte;

    if (*SOUND_CONTROL & SOUND_RECEIVED) {
        byte = *SOUND_DATA;
        sync();
    } else {
        byte = -1;
    }
    return byte;
}
