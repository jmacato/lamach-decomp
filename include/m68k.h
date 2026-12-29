#ifndef M68K_H
#define M68K_H

#include "types.h"

/* Functions of the 68000 programs have no arguments. They take values from the registers and leave results there. A name for a register: `register u8 volume D0;`. */
#define D0 asm("d0")
#define D1 asm("d1")
#define D2 asm("d2")
#define D3 asm("d3")
#define D4 asm("d4")
#define D5 asm("d5")
#define D6 asm("d6")
#define D7 asm("d7")
#define A0 asm("a0")
#define A1 asm("a1")
#define A2 asm("a2")
#define A3 asm("a3")
#define A4 asm("a4")
#define A5 asm("a5")
#define A6 asm("a6")

union RegisterParts {
    u32 l;
    struct { u16 h, w; } w;
    struct { u8 b3, b2, b1, b; } b;
};
#define DATA_REGISTER(name, r) \
    register u32 name r; \
    register u16 name##w r; \
    register u8 name##b r; \
    register union RegisterParts name##_parts r
#define ALL_DATA_REGISTERS \
    DATA_REGISTER(d0, D0); DATA_REGISTER(d1, D1); DATA_REGISTER(d2, D2); DATA_REGISTER(d3, D3); \
    DATA_REGISTER(d4, D4); DATA_REGISTER(d5, D5); DATA_REGISTER(d6, D6); DATA_REGISTER(d7, D7)
#define ALL_ADDRESS_REGISTERS \
    register u8 *a0 A0, *a1 A1, *a2 A2, *a3 A3, *a4 A4, *a5 A5, *a6 A6
/* Part of a register. The instruction leaves the other bits as they are. */
#define LOW_BYTE(name) name##_parts.b.b
#define LOW_WORD(name) name##_parts.w.w

/* Goes to a function that returns to the caller of this one. */
#define JUMP(function) { asm("| jump"); function(); return; }
/* The function that follows in the program is the rest of this one. */
#define FALL_INTO(function) { asm("| falls"); function(); }
/* Drops the return address, so this function returns to the caller of its caller. */
#define LEAVE_CALLER asm("tstl %sp@+")
/* An `rts` at this place. For a plain `return`, GCC can branch to the last `rts` of the function. */
#define RETURN { asm(""); return; }
/* The function ends without an `rts`, because the last instruction is a jump. */
#define NO_RETURN asm("| end")
/* In front of JUMP in an `if`: a short branch goes over the jump. Without it, one long branch goes to the function. */
#define SEPARATE asm("| separate")

#define SWAPPED(value) ((value) >> 8 | (value) << 8)
/* A store that GCC cannot change to `clr`. */
#define MOVE_ZERO(place) (*(volatile typeof(place) *)&(place) = 0)
/* Interrupts or a new bank changed the memory. */
#define MEMORY_CHANGED asm("" : : : "memory")
/* A constant of 32 bits that GCC does not split or keep in a register: FULL(0x00FFFFFF). */
#define FULL(value) ({ extern u8 K##value; (u32)&K##value; })

/* `moveq #0` and `clrl`: the authors used both. */
#define ZERO(name) asm("moveq #0,%0" : "=d"(name))
#define CLEAR(name) asm("clrl %0" : "=d"(name))
/* GCC writes `swap` or `rol` for some shifts. */
#define SHIFT_LEFT(name, bits) asm("lsll %1,%0" : "=d"(name) : "i"(bits), "0"(name))
#define DOUBLE_SIGNED(name) asm("aslw #1,%0" : "=d"(name) : "0"(name))
#define DIVIDE(name, by) asm("divuw %1,%0" : "=d"(name) : "di"(by), "0"(name))
/* Goes to the label if the result is not 0. */
#define DIVIDE_TEST(name, by, label) \
    asm("divuw %1,%0\n\tjne %l2" : "=d"(name) : "d"(by), "i"(&&label), "0"(name))
/* Moves bit 31 out, and goes to the label if it was 0. */
#define SHIFT_OUT(name, label) asm("lsll #1,%0\n\tjcc %l1" : "=d"(name) : "i"(&&label), "0"(name))
/* Adds, and goes to the label. The branch is "jcs" (the sum has more than 8 bits) or "jcc". */
#define ADD_AND_BRANCH(name, value, branch, label) \
    asm("addb %1,%0\n\t" branch " %l2" : "=d"(name) : "dmi"(value), "i"(&&label), "0"(name))
/* A signed constant that GCC compares as it is. It changes `x >= 16` to `x > 15`. */
#define LIMIT(value) ({ s8 limit = value; limit; })
#define ROTATE_LEFT(name, by) { int n = by; name = name << n | name >> (32 - n); }
#define ROTATE_BYTE(name, bits) asm("rolb %1,%0" : "=d"(name) : "i"(bits), "0"(name))
#define RAISE_BIT(name, n) asm("bset %1,%0" : "=d"(name) : "i"(n), "0"(name))
#define DROP_BIT(name, n) asm("bclr %1,%0" : "=d"(name) : "i"(n), "0"(name))
/* Operations with a constant of 32 bits. For the plain form, GCC needs one more register. */
#define OR_LONG(name, bits) asm("oril %1,%0" : "=d"(name) : "i"(bits), "0"(name))
#define AND_LONG(name, bits) asm("andil %1,%0" : "=d"(name) : "i"(bits), "0"(name))
/* Clears bit 7, and goes to the label if it was 0. */
#define TAKE_BIT_7(name, label) asm("bclr #7,%0\n\tjeq %l1" : "=d"(name) : "i"(&&label), "0"(name))
#define TAKE_BIT_31(name, label) asm("bclr #31,%0\n\tjeq %l1" : "=d"(name) : "i"(&&label), "0"(name))
/* Loads a byte or a word into 32 bits. In a loop, GCC moves the `clrl` of a plain cast to a place in front of the loop. */
#define LOAD_BYTE(name, value) { name = 0; LOW_BYTE(name) = value; }
#define LOAD_WORD(name, value) { name = 0; LOW_WORD(name) = value; }
/* `clr` and `st` are shorter, but the authors stored FF as a value. */
#define MOVE_FF(place) asm("moveb #255,%0" : "=m"(place))
#define SET_STACK(place) asm("lea %a0,%%sp" : : "i"(place))
#define MOVE_ADDRESS(name, place) asm("moveal %1,%0" : "=a"(name) : "i"(place))
#define ADD_BYTES(name, bytes) asm("lea %0@(%c1),%0" : "=a"(name) : "i"(bytes), "0"(name))
#define ADD_LONG(name, bytes) asm("addal %1,%0" : "=a"(name) : "i"(bytes), "0"(name))
/* Adds a distance of 16 bits with a sign. */
#define ADD_WORD(name, value) asm("addaw %1,%0" : "=a"(name) : "dm"(value), "0"(name))
/* An address of 32 bits, also for a place that is near. */
#define LONG_ADDRESS(name, place) asm("lea %a1:l,%0" : "=a"(name) : "i"(place))

/* Goes to one of the branches after a label. Each branch has 2 or 4 bytes. */
#define BRANCH_INTO(label, offset, pointer) \
    { asm("lea %%pc@(%l1,%2:w),%0" : "=a"(pointer) : "i"(&&label), "d"(offset)); goto *(void *)(pointer); }
/* The same for a table of branches in another function. */
#define JUMP_INTO(table, offset, pointer) \
    { asm("lea %%pc@(%a1,%2:w),%0\n\tjmp %0@" : "=a"(pointer) : "i"(table), "d"(offset)); NO_RETURN; }
#define SHORT_BRANCH(label) asm("bras %l0" : : "i"(&&label))
#define LONG_BRANCH(label) asm("braw %l0" : : "i"(&&label))
#define LONG_JUMP(function) asm("braw %a0" : : "i"(function))

/* A table of distances from the table to functions, with a word for each one. */
#define JUMP_BY_TABLE(table, offset) \
    { asm("movew %%pc@(%a1,%0:w),%0\n\tjmp %%pc@(%a1,%0:w)" : : "d"(offset), "i"(table)); NO_RETURN; }
#define STRING_OF(text) #text
#define STRING(text) STRING_OF(text)
#define TABLE(table) ".text\n.globl _" STRING(table) "\n_" STRING(table) ":\n"
#define TABLE_ENTRY(table, function) "\t.short _" STRING(function) " - _" STRING(table) "\n"
/* A value at a distance in bytes from a pointer. */
#define AT(type, base, offset) (*(type *)((u8 *)(base) + (s16)(offset)))
#define FIELD_AT(type, base, offset, distance) (*(type *)((u8 *)(base) + (s16)(offset) + (distance)))
/* The same memory as another type. */
#define AS(type, place) (((struct { type value; } *)&(place))->value)
/* The distance of a field from the start of its structure. */
#define OFFSET_OF(type, field) ((u32)&((type *)0)->field)
/* Parts of a larger value. */
#define FIRST_BYTE(place) AS(u8, place)
#define SECOND_BYTE(place) (((struct { u8 first, second; } *)&(place))->second)
#define LOW_HALF(place) (((struct { u16 high, low; } *)&(place))->low)
/* Changes a value at an address with an index: CHANGE(AT(u8, note, offset), |= 1). */
#define CHANGE(place, operation) { typeof(place) *at = &(place); *at operation; }
#define NEGATE(place) { typeof(place) *at = &(place); *at = -*at; }
/* One flag of a byte at an even address: `bset` and `bclr`. For `|=` and `&=` with a byte, GCC gives `orb` and `andb`. */
#define SET_FLAG(place, flag) (AS(u32, place) |= (u32)(flag) << 24)
#define CLEAR_FLAG(place, flag) (AS(u32, place) &= ~((u32)(flag) << 24))
/* Copies a field of 16 bits to another field of the same structure, at an address with an index. */
#define COPY_FIELD(type, base, offset, to, from) \
    asm("movew %0@(%c2,%1:w),%0@(%c3,%1:w)" : : "a"(base), "d"(offset), \
        "i"(OFFSET_OF(type, from)), "i"(OFFSET_OF(type, to)))
/* Bit `n` of a byte at an address with an index. */
#define SET_BIT_AT(place, n) asm("bset %1,%0" : "=m"(place) : "di"(n))
#define CLEAR_BIT_AT(place, n) asm("bclr %1,%0" : "=m"(place) : "di"(n))
/* Goes to the label if the bit is 0. */
#define TEST_BIT_AT(place, n, label) asm("btst %1,%0\n\tjeq %l2" : : "m"(place), "di"(n), "i"(&&label))
#define BIT_OF(flag) \
    ((flag) >> 7 ? 7 : (flag) >> 6 ? 6 : (flag) >> 5 ? 5 : (flag) >> 4 ? 4 : (flag) >> 3 ? 3 : (flag) >> 2 ? 2 : (flag) >> 1)
#define SET_FLAG_AT(place, flag) SET_BIT_AT(place, BIT_OF(flag))
/* The next branch or call has a distance of 16 bits. */
#define FAR asm("| far")
#define LONG(condition) (({ FAR; }), condition)
/* Reads a value and does not use it. The authors move a pointer in this way. */
#define SKIP(pointer) { register float result asm("fp0"); if (*(pointer)++ == 0) result = 0; }
#define SET_STATUS(value) asm("movew %0,%%sr" : : "i"(value))
#define DISABLE_INTERRUPTS asm("oriw #0x700,%sr")
#define ENABLE_INTERRUPTS asm("andiw #-0x701,%sr")
#define PUSH(registers) asm("moveml " registers ",%sp@-")
#define POP(registers) asm("moveml %sp@+," registers)

/* GCC forgets what it knows about the value of a register. */
#define HIDE_DATA(r) asm("" : "=d"(r) : "0"(r))
#define HIDE_ADDRESS(r) asm("" : "=a"(r) : "0"(r))
/* Keeps equal code before and after it apart. Each place has another number. */
#define WALL(n) asm volatile("" : : "i"(n))
/* The link step removes the `nop` that GCC adds after a function, so this one has no name. */
#define NOP asm(".short 0x4e71")
/* Before a function: `return` gives `rte`. */
#define INTERRUPT asm("| interrupt");

#endif
