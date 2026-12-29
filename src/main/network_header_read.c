#include "network.h"

void network_header_read(s32 *header)
{
    *header++ = NETWORK_HEADER[0];
    *header++ = NETWORK_HEADER[1];
    *header++ = NETWORK_HEADER[2];
    *header++ = NETWORK_HEADER[3];
    *header++ = NETWORK_HEADER[4];
    *header++ = NETWORK_HEADER[5];
    *header++ = NETWORK_HEADER[6];
    *header = NETWORK_HEADER[7];
}
