#include "system.h"
#include "asm.h"
#include "sound.h"

/* With a filter, only the commands that it lists go to the sound board. */
s32 sound_send(s32 command)
{
    s32 full;
    s32 next;
    const SoundFilter *filter;

    if (sound_filter != 0) {
        for (filter = sound_filter; filter->mask != 0; filter++) {
            if ((command & filter->mask) == filter->value) {
                goto send;
            }
        }
        return 0;
    }

send:
    full = 0;
    next = (sound_queue.write + 1) & (SOUND_COMMANDS - 1);
    if (next != sound_queue.read) {
        sound_queue.command[sound_queue.write] = command & 0xFFFFFF;
        sound_queue.write = next;
        if (sound_port_idle != 0) {
            busy_wait(SOUND_PORT_DELAY);
            sound_port_idle = 0;
            port_write(SOUND_PORT_SEND, SOUND_CONTROL);
        }
    } else {
        full = 1;
    }
    return full;
}
