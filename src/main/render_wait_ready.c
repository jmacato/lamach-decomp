#include "render.h"

/* The status is read only once: without the ready bit the loop does not end. */
void render_wait_ready(void)
{
    u32 ready = RENDER_STATUS & 1;

    do {
    } while (ready == 0);
}
