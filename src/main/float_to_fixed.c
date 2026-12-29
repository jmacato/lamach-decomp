#include "types.h"
#include "system.h"

#define SET_SIGN(fixed) do { fixed |= 1 << (whole + fraction); } while (0)

/* The sign bit stands above the whole part. A value that is too large gives the largest number. */
u32 float_to_fixed(f32 value, s32 has_sign, s32 whole, s32 fraction)
{
    f32 zero = 0.0f;
    f32 size;
    u32 fixed;

    if (!has_sign && value < zero) {
        value = -value;
        size = __builtin_fabs(value);
    } else {
        size = __builtin_fabs(value);
    }
    do {
        if (size < (f32)(1 << whole)) {
            fixed = size * (1 << fraction);
            if (value < 0.0f)
                SET_SIGN(fixed);
            break;
        }
        fixed = (1 << (whole + fraction + 1)) - 1;
        if (value < zero)
            SET_SIGN(fixed);
    } while (0);
    return fixed;
}
