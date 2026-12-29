#ifndef SPECIAL_H
#define SPECIAL_H
/* Instructions that the compiler cannot generate by itself. */
static __inline__ u32 load_le(u32 *address) { u32 value; __asm__ __volatile__("lwbrx %0,0,%1" : "=r"(value) : "r"(address)); return value; }
static __inline__ void store_le(u32 value, u32 *address) { __asm__ __volatile__("stwbrx %0,0,%1" : : "r"(value), "r"(address)); }
static __inline__ u32 load_word(const u32 *address) { u32 value; __asm__ __volatile__("lwzx %0,0,%1" : "=r"(value) : "r"(address)); return value; }
static __inline__ void store_word(u32 value, u32 *address) { __asm__ __volatile__("stwx %0,0,%1" : : "r"(value), "r"(address)); }
static __inline__ u32 time_base(void) { u32 value; __asm__ __volatile__("mftb %0" : "=r"(value)); return value; }
static __inline__ void set_time_base(u32 value) { __asm__ __volatile__("mttbl %0" : : "r"(value)); }
static __inline__ void set_decrementer(u32 value) { __asm__ __volatile__("mtdec %0" : : "r"(value)); }
static __inline__ void sync(void) { __asm__ __volatile__("sync"); }
static __inline__ void isync(void) { __asm__ __volatile__("isync"); }
#endif
