#ifndef GAMMA_H
#define GAMMA_H

#include "types.h"

typedef struct { u8 red, green, blue; } Color;

extern const Color gamma_normal[256];
extern const Color gamma_bright[256];

extern void gamma_write(const u8 *red, const u8 *green, const u8 *blue);

extern void gamma_init(void);

extern void gamma_table_reset(void);

extern void gamma_table_send(u32 address, const u16 *levels, u32 count);
#endif
