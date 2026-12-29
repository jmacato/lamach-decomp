#include "system.h"
#include "asm.h"
#include "sound.h"

extern s32 sound_port_state;

const SoundFilter *sound_filter = 0;

void sound_port_init(void)
{
    u8 *port;

    sound_port_state = 0;
    sound_filter = 0;
    sound_queue.read = 0;
    sound_queue.write = 0;
    sound_queue.command[sound_queue.write++] = SOUND_RESET;

    port = SOUND_CONTROL;
    port_write(0, port);
    busy_wait(SOUND_PORT_DELAY);
    port_write(0, port);
    busy_wait(SOUND_PORT_DELAY);
    port_write(0, port);
    busy_wait(SOUND_PORT_DELAY);
    port_write(0x40, port);
    busy_wait(SOUND_PORT_DELAY);
    port_write(0x4E, port);
    busy_wait(SOUND_PORT_DELAY);
    port_write(0x37, port);
    busy_wait(SOUND_PORT_DELAY);

    sound_queue_byte = 0;
    busy_wait(0xD000000);
    sound_port_idle = 0;
    port_write(SOUND_PORT_SEND, port);
    board_state.sound = 1;
}
