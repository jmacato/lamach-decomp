#include "render.h"
#include "dct.h"

static __inline__ s32 clip(f32 value)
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

const f64 dct_cosines[8][8] = {
    { 0.353553, 0.353553, 0.353553, 0.353553, 0.353553, 0.353553, 0.353553, 0.353553 },
    { 0.490393, 0.415735, 0.277785, 0.097545, -0.097545, -0.277785, -0.415735, -0.490393 },
    { 0.46194, 0.191342, -0.191342, -0.46194, -0.46194, -0.191342, 0.191342, 0.46194 },
    { 0.415735, -0.097545, -0.490393, -0.277785, 0.277785, 0.490393, 0.097545, -0.415735 },
    { 0.353553, -0.353553, -0.353553, 0.353553, 0.353553, -0.353553, -0.353553, 0.353553 },
    { 0.277785, -0.490393, 0.097545, 0.415735, -0.415735, -0.097545, 0.490393, -0.277785 },
    { 0.191342, -0.46194, 0.46194, -0.191342, -0.191342, 0.46194, -0.46194, 0.191342 },
    { 0.097545, -0.277785, 0.415735, -0.490393, 0.490393, -0.415735, 0.277785, -0.097545 },
};

const f64 dct_cosines_turned[8][8] = {
    { 0.353553, 0.490393, 0.46194, 0.415735, 0.353553, 0.277785, 0.191342, 0.097545 },
    { 0.353553, 0.415735, 0.191342, -0.097545, -0.353553, -0.490393, -0.46194, -0.277785 },
    { 0.353553, 0.277785, -0.191342, -0.490393, -0.353553, 0.097545, 0.46194, 0.415735 },
    { 0.353553, 0.097545, -0.46194, -0.277785, 0.353553, 0.415735, -0.191342, -0.490393 },
    { 0.353553, -0.097545, -0.46194, 0.277785, 0.353553, -0.415735, -0.191342, 0.490393 },
    { 0.353553, -0.277785, -0.191342, 0.490393, -0.353553, -0.097545, 0.46194, -0.415735 },
    { 0.353553, -0.415735, 0.191342, 0.097545, -0.353553, 0.490393, -0.46194, 0.277785 },
    { 0.353553, -0.490393, 0.46194, -0.415735, 0.353553, -0.277785, 0.191342, -0.097545 },
};

/* Unpacks a block of 8 by 8 gray pixels to column x of the strip. */
void dct_block_gray(BitStream *stream, s32 x)
{
    f64 line[8];
    f32 sum;
    s32 i, j;
    s32 row, column;

    for (j = 0; j < 64; j++) {
        row = dct_order[j].row;
        column = dct_order[j].column;
        dct_gray[row][column] = dct_value_read(stream) * dct_steps[row][column];
    }

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            line[j] = dct_gray[j][0] * dct_cosines[0][i]
                      + dct_gray[j][1] * dct_cosines[1][i]
                      + dct_gray[j][2] * dct_cosines[2][i]
                      + dct_gray[j][3] * dct_cosines[3][i]
                      + dct_gray[j][4] * dct_cosines[4][i]
                      + dct_gray[j][5] * dct_cosines[5][i]
                      + dct_gray[j][6] * dct_cosines[6][i]
                      + dct_gray[j][7] * dct_cosines[7][i];
        }
        for (j = 0; j < 8; j++) {
            sum = 128.0
                  + dct_cosines_turned[j][0] * line[0]
                  + dct_cosines_turned[j][1] * line[1]
                  + dct_cosines_turned[j][2] * line[2]
                  + dct_cosines_turned[j][3] * line[3]
                  + dct_cosines_turned[j][4] * line[4]
                  + dct_cosines_turned[j][5] * line[5]
                  + dct_cosines_turned[j][6] * line[6]
                  + dct_cosines_turned[j][7] * line[7];
            dct_grays[j * dct_width + i + x] = clip(sum);
        }
    }
}
