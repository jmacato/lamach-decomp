#ifndef FABS_H
#define FABS_H
#include "types.h"

typedef union {
    f32 f;
    s32 i;
} Word;

/* The union and the loop make the compiler load the value into the register that the original uses. */
static __inline__ f32 word_fabs(f32 value)
{
    Word word;
    f32 result;

    word.f = value;
    do {
        result = __builtin_fabs(word.f);
    } while (0);
    return result;
}
#endif
