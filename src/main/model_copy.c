#include "render.h"

#define TO_BUFFER ((u32 *)-1)

/* Copies a model, also to the end of the model buffer. Returns the start of the copy. */
u32 *model_copy(const u32 *from, u32 *to)
{
    u32 *start;
    s32 append;
    s32 last;
    s32 corners;

    if (to == TO_BUFFER) {
        to = model_buffer;
        append = 1;
    } else {
        append = 0;
    }
    start = to;
    do {
        corners = *from & POLYGON_QUAD ? 4 : 3;
        *to++ = *from++;
        last = *from >> 2 & 1;
        *to++ = *from++;
        *to++ = *from++;
        *to++ = *from++;
        *to++ = *from++;
        *to++ = *from++;
        *to++ = *from++;
        while (corners > 0) {
            *to++ = *from++;
            *to++ = *from++;
            *to++ = *from++;
            *to++ = *from++;
            corners--;
        }
    } while (!last);
    if (append)
        model_buffer = to;
    return start;
}
