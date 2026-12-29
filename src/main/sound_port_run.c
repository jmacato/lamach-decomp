#include "system.h"
#include "asm.h"
#include "sound.h"

/* Sends the next byte of the queue. A reset is only one byte long. */
void sound_port_run(void)
{
    u32 command;
    u32 byte;

    if (sound_queue.read == sound_queue.write) {
        return;
    }
    command = sound_queue.command[sound_queue.read];
    if (command == SOUND_RESET) {
        byte = 0xFF;
        sound_queue.read = (sound_queue.read + 1) & (SOUND_COMMANDS - 1);
        sound_queue_byte = 0;
    } else if (sound_queue_byte == 0) {
        byte = command >> 16 & 0xFF;
        sound_queue_byte++;
    } else if (sound_queue_byte == 1) {
        byte = command >> 8 & 0xFF;
        sound_queue_byte++;
    } else {
        byte = command & 0xFF;
        sound_queue.read = (sound_queue.read + 1) & (SOUND_COMMANDS - 1);
        sound_queue_byte = 0;
    }

    while (!(port_read(SOUND_CONTROL) & SOUND_CAN_SEND)) {
    }
    port_write(byte, SOUND_DATA);
    if (sound_queue_byte == 0 && sound_queue.read == sound_queue.write) {
        busy_wait(SOUND_PORT_DELAY);
        port_write(SOUND_PORT_STOP, SOUND_CONTROL);
        sound_port_idle = 1;
    }
}
