#include "settings.h"
#include "network.h"
#include "render.h"
#include "text.h"

s32 network_test(s32 tries, void (*show)())
{
    s32 status;
    s32 detail;
    s32 frame;
    s32 blink;

    network_reset();
    if (game_settings.link == LINK_NONE) {
        return 0;
    }

    blink = 0;
    while ((status = network_status_read()) == NETWORK_STARTS) {
        text_locate(4, 9);
        if ((blink & 31) == 0) {
            text_printf("INITIALIZING BOARD");
        } else if ((blink & 31) == 16) {
            text_printf("                  ");
        }
    }
    status = network_status_read();
    if (status == NETWORK_ERROR) {
        text_locate(0, 9);
        text_printf("BOARD ERROR DETECTED!");
        return 0;
    }

    text_locate(0, 9);
    text_printf("                    ");
    for (frame = 0; tries > 0; tries--, frame++) {
        status = network_status_read();
        detail = network_detail_read();
        if (show) {
            show(frame, detail, status);
        } else {
            text_locate(0, 3);
            text_printf("COM.BOARD MODE : %d", game_settings.link);
            text_locate(0, 5);
            text_printf("COM.BOARD PACKET SIZE : %04x", game_settings.packet);
            text_locate(0, 7);
            text_printf("COM.BOARD STATUS : %08x %08x", detail, status);
            text_locate(0, 9);
            if ((frame & 31) == 0) {
                text_printf("CHECKING NETWORK");
            } else if ((frame & 31) == 16) {
                text_printf("                ");
            }
        }

        if (status == NETWORK_NO_CARRIER) {
            text_locate(0, 9);
            if (frame & 1) {
                text_printf("NO CARRIER, CONNECTION TIMEOUT");
            } else {
                text_printf("                              ");
            }
        } else {
            text_locate(0, 9);
            text_printf("                              ");
            if (status != 0) {
                break;
            }
        }
        frame_wait();
    }

    if (show == 0) {
        text_locate(0, 6);
        text_printf("                ");
    }
    return status;
}
