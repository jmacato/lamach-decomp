#include "text.h"

s32 text_get_plane(void)
{
    return text_console.flags & TEXT_PLANE;
}
