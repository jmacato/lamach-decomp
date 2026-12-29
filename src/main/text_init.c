#include "text.h"

void text_init(void)
{
    text_select_plane(0);
    text_console.output = text_print;
    text_console.color = 0;
    tile_script.color = 0;
    tile_script.depth = 0;
}
