#include "types.h"
#include "game.h"
#include "text.h"

/* The macros of <stdarg.h>. */
typedef struct {
    char gpr;
    char fpr;
    char *overflow_arg_area;
    char *reg_save_area;
} va_list[1];

typedef struct {
    long gp_save[8];
    double fp_save[8];
} va_regsave_t;

#define VA_FP_REGSAVE(AP, TYPE) \
    ((TYPE *)(void *)(&(((va_regsave_t *)(AP)->reg_save_area)->fp_save[(int)(AP)->fpr])))
#define VA_GP_REGSAVE(AP, TYPE) \
    ((TYPE *)(void *)(&(((va_regsave_t *)(AP)->reg_save_area)->gp_save[(int)(AP)->gpr])))

#define va_start(AP, LASTARG) \
    (__builtin_next_arg(LASTARG), __extension__ ({ \
        register int words = __builtin_args_info(0); \
        (AP)->gpr = (words < 8) ? words : 8; \
        (AP)->fpr = __builtin_args_info(1) - 33; \
        (AP)->reg_save_area = ((char *)__builtin_frame_address(0)) + __builtin_args_info(4); \
        (AP)->overflow_arg_area = ((char *)__builtin_saveregs() \
            + ((words >= 8) ? words - 8 : 0) * sizeof(long)); \
        (void)0; \
    }))

#define va_float_p(TYPE) (__builtin_classify_type(*(TYPE *)0) == 8)
#define va_longlong_p(TYPE) ((__builtin_classify_type(*(TYPE *)0) == 1) && (sizeof(TYPE) == 8))
#define va_aggregate_p(TYPE) (__builtin_classify_type(*(TYPE *)0) >= 12)
#define va_size(TYPE) ((sizeof(TYPE) + sizeof(long) - 1) / sizeof(long))

#define va_arg(AP, TYPE) \
    __extension__ (*({ \
        register TYPE *ptr; \
        if (va_float_p(TYPE) && (AP)->fpr < 8) { \
            ptr = VA_FP_REGSAVE(AP, TYPE); \
            (AP)->fpr++; \
        } else if (va_aggregate_p(TYPE) && (AP)->gpr < 8) { \
            ptr = *VA_GP_REGSAVE(AP, TYPE *); \
            (AP)->gpr++; \
        } else if (!va_float_p(TYPE) && !va_aggregate_p(TYPE) && (AP)->gpr + va_size(TYPE) <= 8 \
                   && (!va_longlong_p(TYPE) || (AP)->gpr + va_size(TYPE) <= 7)) { \
            if (va_longlong_p(TYPE) && ((AP)->gpr & 1) != 0) \
                (AP)->gpr++; \
            ptr = VA_GP_REGSAVE(AP, TYPE); \
            (AP)->gpr += va_size(TYPE); \
        } else if (!va_float_p(TYPE) && !va_aggregate_p(TYPE) && (AP)->gpr < 8) { \
            (AP)->gpr = 8; \
            ptr = (TYPE *)(void *)((AP)->overflow_arg_area); \
            (AP)->overflow_arg_area += va_size(TYPE) * sizeof(long); \
        } else if (va_aggregate_p(TYPE)) { \
            ptr = *(TYPE **)(void *)((AP)->overflow_arg_area); \
            (AP)->overflow_arg_area += sizeof(TYPE *); \
        } else { \
            if (va_longlong_p(TYPE) && ((long)(AP)->overflow_arg_area & 4) != 0) \
                (AP)->overflow_arg_area += 4; \
            ptr = (TYPE *)(void *)((AP)->overflow_arg_area); \
            (AP)->overflow_arg_area += va_size(TYPE) * sizeof(long); \
        } \
        ptr; \
    }))

enum { EXPONENT_MIN = -1022, EXPONENT_MAX = 1023 };

extern char *strcpy(char *, const char *);

static __inline__ u32 count_digits(u32 number, u32 base)
{
    u32 limit = base;
    u32 count = 1;
    u32 next;

    while (number >= limit) {
        next = limit * base;
        if (limit > next) {
            break;
        }
        limit = next;
        count++;
    }
    return count;
}

static __inline__ u32 power(u32 base, u32 exponent)
{
    u32 result = 1;
    u32 i;

    for (i = 0; i < exponent; i++) {
        result *= base;
    }
    return result;
}

static __inline__ char *put_unsigned(u32 base, u32 width, u32 number, char *out)
{
    u32 divisor;
    u32 digit;
    u32 i;

    if (width == 0) {
        width = count_digits(number, base);
    }
    divisor = power(base, width - 1);
    for (i = 0; i < width; i++) {
        digit = number / divisor;
        number -= digit * divisor;
        divisor /= base;
        *out++ = digit + '0';
    }
    return out;
}

static __inline__ char *put_decimal(u32 width, u32 number, char *out)
{
    char digits[16];
    s32 i;

    i = 0;
    while (number) {
        digits[i++] = number % 10 + '0';
        number /= 10;
    }
    if (i == 0) {
        digits[0] = '0';
        i = 1;
    }
    while (i < width) {
        digits[i++] = ' ';
    }
    while (i-- > 0) {
        *out++ = digits[i];
    }
    return out;
}

static __inline__ char *put_sign(char *out, s32 *value)
{
    s32 number = *value;

    if (number < 0) {
        *out++ = '-';
        *value = -number;
    }
    return out;
}

static __inline__ char *put_signed(char *out, s32 number, u32 width)
{
    out = put_sign(out, &number);
    return put_decimal(width, number, out);
}

static __inline__ char *put_hex(u32 width, u32 number, char *out)
{
    u32 count = 1;
    u32 mask = 0xFFFFFFF0;

    while (number & mask) {
        count++;
        mask <<= 4;
    }
    if (width < count) {
        width = count;
    }
    number <<= (8 - width) * 4;
    while (width-- > 0) {
        *out++ = "0123456789ABCDEF"[number >> 28];
        number <<= 4;
    }
    return out;
}

char *float_to_exponent_text(f64 value, char *out)
{
    s32 power10;
    s32 i;
    f64 scale;

    if (value < 0.0) {
        *out++ = '-';
        value = -value;
    } else {
        *out++ = '+';
    }
    power10 = 0;
    if (value == 0.0) {
        strcpy(out, "0.00000e+000");
        return out + 12;
    }
    while (value >= 10.0 && power10 <= EXPONENT_MAX) {
        value /= 10.0;
        power10++;
    }
    if (power10 > EXPONENT_MAX) {
        strcpy(out, "INF");
        out += 3;
    }
    while (value < 1.0 && power10 >= EXPONENT_MIN) {
        value *= 10.0;
        power10--;
    }
    if (power10 < EXPONENT_MIN) {
        strcpy(out, "0.00000e+000");
        return out + 12;
    }
    for (i = 0, scale = 1.0; i < 6; i++, scale *= 10.0) {
        *out++ = (s32)(value * scale) % 10 + '0';
        if (i == 0) {
            *out++ = '.';
        }
    }
    *out++ = 'e';
    if (power10 < 0) {
        *out++ = '-';
        power10 = -power10;
    } else {
        *out++ = '+';
    }
    return put_unsigned(10, 3, power10, out);
}

char *float_to_decimal_text(f64 value, char *out)
{
    s32 count;
    s32 digit;
    f64 scale;

    if (value < 0.0) {
        *out++ = '-';
        value = -value;
    } else {
        *out++ = '+';
    }
    if (value == 0.0) {
        strcpy(out, "0.0000000");
        return out + 9;
    }
    count = 0;
    if (value >= 1.0) {
        scale = 1.0;
        while (scale <= value) {
            scale *= 10.0;
        }
        while (scale >= 10.0) {
            scale /= 10.0;
            digit = value / scale;
            *out++ = digit + '0';
            count++;
            value -= scale * digit;
        }
    } else {
        *out++ = '0';
        count++;
    }
    *out++ = '.';
    do {
        value *= 10.0;
        *out++ = (s32)value % 10 + '0';
        count++;
    } while (count <= 7);
    return out;
}

void text_printf(const u8 *format, ...)
{
    va_list args;
    char line[1024];
    char *out;
    char *string;
    u8 c;
    u8 number;

    va_start(args, format);
    out = line;
    while ((c = *format++) != 0) {
        if (c == '%') {
            number = 0;
            while ((c = *format++) != 0 && c >= '0' && c <= '9') {
                number = number * 10 + (u8)(c - '0');
            }
            if (c == '.') {
                while ((c = *format++) != 0 && c >= '0' && c <= '9') {
                }
            }
            switch (c) {
            case 'b':
                out = put_unsigned(2, number, va_arg(args, u32), out);
                break;
            case 'd':
                out = put_signed(out, va_arg(args, s32), number);
                break;
            case 'u':
                out = put_unsigned(10, number, va_arg(args, u32), out);
                break;
            case 'x':
            case 'h':
                out = put_hex(number ? number : 8, va_arg(args, u32), out);
                break;
            case 'f':
                out = float_to_decimal_text(va_arg(args, f64), out);
                break;
            case 'e':
            case 'g':
                out = float_to_exponent_text(va_arg(args, f64), out);
                break;
            case 's':
                string = va_arg(args, char *);
                string_copy(out, string);
                out += string_length(string);
                break;
            case 'c':
                *out++ = va_arg(args, s32);
                break;
            case '%':
                *out++ = '%';
                break;
            }
        } else if (c == '\\') {
            c = *format++;
            if (c >= '0' && c <= '7') {
                number = c - '0';
                while ((c = *format++) != 0 && c >= '0' && c <= '7') {
                    number = number * 8 + (u8)(c - '0');
                }
                if (number) {
                    *out++ = number;
                }
                if (c == 0) {
                    break;
                }
                *out++ = c;
            } else {
                switch (c) {
                case 'n':
                    *out++ = '\n';
                    break;
                case '\\':
                    *out++ = '\\';
                    break;
                }
            }
        } else {
            *out++ = c;
        }
    }
    *out = 0;
    text_console.output(line);
}
