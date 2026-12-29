#include "board.h"
#include "network.h"

void network_stop(void)
{
    if (board_state.link) {
        NETWORK_RUN = 0;
    }
}
