#include "network.h"
#include "render.h"

void network_reset(void)
{
    NETWORK_RUN = 0;
    frame_wait();
    NETWORK_RUN = 0xFF;
    frame_wait();
}
