#ifndef DCT_H
#define DCT_H

#include "types.h"
#include "render.h"

typedef struct {
    s32 row, column;
} BlockPlace;

extern BlockPlace dct_order[64];
extern const f64 dct_cosines[8][8];
extern const f64 dct_cosines_turned[8][8];
extern f64 dct_gray[8][8];
extern f64 dct_blue[8][8], dct_green[8][8], dct_red[8][8];
extern f64 dct_blue_line[8], dct_green_line[8], dct_red_line[8];
extern u16 dct_strip[];
extern BitStream dct_stream;

extern void dct_steps_init();

extern s32 dct_value_read();

extern void dct_block_gray(BitStream *stream, s32 x);

extern void dct_block_color(BitStream *stream, s32 x);

extern u8 *dct_strip_store_gray(u8 *to, const u8 *from);

extern u16 *dct_strip_store_color(u16 *to, const u16 *from);

extern u8 *dct_decode_gray(BitStream *stream, u8 *out, BitStream *mask);

extern u16 *dct_decode_color(BitStream *stream, u16 *out, BitStream *mask);

extern u32 dct_decode(BitStream *stream, void *out);

extern u32 bits_read_32();
#endif
