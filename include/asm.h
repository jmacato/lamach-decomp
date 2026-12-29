#ifndef ASM_H
#define ASM_H
/* Instructions that the compiler cannot generate by itself. */

#include "special.h"
#include "fast_sqrt.h"

/* Exception: the original accesses to the serial port. C gives other registers for them. */
static __inline__ u32 port_read(u8 *address)
{
    u32 value;

    __asm__ __volatile__("lbz %0,0(%1)" : "=r"(value) : "r"(address));
    return value;
}

static __inline__ void port_write(u32 value, u8 *address)
{
    __asm__ __volatile__("stb %0,0(%1)" : : "r"(value), "r"(address));
}

/* Exception: C can give fctiwz only with another store. The fixed 0 in stfdx cannot come from C. */
static __inline__ s32 float_to_int(f32 value, s32 *words)
{
    f64 bits;

    __asm__ __volatile__("fctiwz %0,%1" : "=f"(bits) : "f"(value));
    __asm__ __volatile__("stfdx %0,0,%1" : : "f"(bits), "r"(words) : "memory");
    return words[1];
}

#define LOAD_WORD(value, address) \
    __asm__ __volatile__("lwzx %0,0,%1" : "=r"(value) : "r"(address))
#endif
