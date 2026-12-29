#include "types.h"
#include "game.h"

s32 string_length(const u8 *text)
{
    const u8 *end = text;

    while (*end++) {
    }
    return end - text - 1;
}
