#include "render.h"
#include "dct.h"

#define ROW_SUM(block, row, x) \
    (block[row][0] * cosines[0][x] + block[row][1] * cosines[1][x] \
     + block[row][2] * cosines[2][x] + block[row][3] * cosines[3][x] \
     + block[row][4] * cosines[4][x] + block[row][5] * cosines[5][x] \
     + block[row][6] * cosines[6][x] + block[row][7] * cosines[7][x])

#define COLUMN_SUM(line, y) \
    (128.0 + dct_cosines_turned[y][0] * line[0] + dct_cosines_turned[y][1] * line[1] \
     + dct_cosines_turned[y][2] * line[2] + dct_cosines_turned[y][3] * line[3] \
     + dct_cosines_turned[y][4] * line[4] + dct_cosines_turned[y][5] * line[5] \
     + dct_cosines_turned[y][6] * line[6] + dct_cosines_turned[y][7] * line[7])

static __inline__ u8 clip(f32 value)
{
    s32 level;

    if (value < 0.0) {
        level = 0;
    } else {
        level = value + 0.5;
        if (level > 255)
            level = 255;
    }
    return level;
}

/* Unpacks a block of 8 by 8 color pixels to column x of the strip. */
void dct_block_color(BitStream *stream, s32 x)
{
    s32 i, j;
    const f64 (*cosines)[8];

    for (i = 0; i < 64; i++) {
        s32 row = dct_order[i].row;
        s32 column = dct_order[i].column;

        dct_blue[row][column] = dct_value_read(stream) * dct_steps[row][column];
        dct_green[row][column] = dct_value_read(stream) * dct_steps[row][column];
        dct_red[row][column] = dct_value_read(stream) * dct_steps[row][column];
    }

    for (j = 0; j < 8; j++) {
        cosines = dct_cosines;
        for (i = 0; i < 8; i++) {
            dct_blue_line[i] = ROW_SUM(dct_blue, i, j);
            dct_green_line[i] = ROW_SUM(dct_green, i, j);
            dct_red_line[i] = ROW_SUM(dct_red, i, j);
        }
        cosines = dct_cosines_turned;
        for (i = 0; i < 8; i++) {
            u32 blue = clip(COLUMN_SUM(dct_blue_line, i));
            u32 green = clip(COLUMN_SUM(dct_green_line, i));
            u32 red = clip(COLUMN_SUM(dct_red_line, i));

            if (dct_format == TEXTURE_RGB_ALPHA)
                dct_colors[i * dct_width + j + x] = blue >> 4 | (green & 0xF0) | (red & 0xF0) << 4;
            else
                dct_colors[i * dct_width + j + x] = blue >> 3 | (green & 0xF8) << 2 | (red & 0xF8) << 7;
        }
    }
}
