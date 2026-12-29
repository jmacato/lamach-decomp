#include "menu.h"

#define PLACE_KIND(place) ((s32)((place) >> 24 & 15))
#define PLACE_FLAGS(place) ((place) >> 24 & 0xF0)
#define PLACE_VALUE_X(place) ((place) >> 16 & 0xFF)
#define PLACE_X(place) ((place) >> 8 & 0xFF)
#define PLACE_Y(place) ((place) & 0xFF)

#define PLACE_HAS_VALUE_X 0x10

enum { PLACE_BELOW = 1, PLACE_AT = 2, PLACE_RIGHT = 4 };

extern s32 assign_first_y;

void assign_item_locate(s8 item)
{
    u8 i;
    u32 place;

    assign_item_x = assign_item_y = i = 0;
    assign_value_x = 24;
    for (; item >= i; i++) {
        place = assign_items[i].place;
        switch (PLACE_KIND(place)) {
        case PLACE_BELOW:
            assign_item_y += PLACE_Y(place);
            break;
        case PLACE_AT:
            assign_item_x = PLACE_X(place);
            assign_first_y = assign_item_y = PLACE_Y(place);
            break;
        case PLACE_RIGHT:
            assign_item_x += PLACE_X(place);
            assign_item_y = assign_first_y;
            break;
        }
        if (PLACE_FLAGS(place) == PLACE_HAS_VALUE_X)
            assign_value_x = PLACE_VALUE_X(place);
    }
}
