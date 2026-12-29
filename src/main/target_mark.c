#include "translate.h"
#include "fast_sqrt.h"
#include "camera.h"
#include "enemy.h"
#include "boss.h"
#include "draw.h"
#include "layer.h"
#include "player.h"
#include "vector.h"

/* The marks grow with the distance, because they must stay visible. */
#define MARK_GROWTH 0.02
#define MARK_NEAR_SIZE 0.5

#define MARK_SHAPE 5
#define MODEL_MARK_1 1714
#define MODEL_MARK_2 1715

/* A target that is behind something for this time gets no mark. */
#define HIDDEN_FRAMES 10

typedef struct { s32 *models; u32 count; } MarkShape;

extern s32 target_mark_style;

s32 target_mark_shape_1[] = {
    6286, 6287, 6288, 6289, 6290, 6291, 6292, 6293, 6294, 6295, 6296, 6297, 6298, 6299, 6300, 6301,
    6302, 6303, 6304, 6305, 6306, 6307, 6308, 6309, 6310, 6311, 6312, 6313, 6314, 6315,
};
s32 target_mark_shape_2[] = {
    1380, 1381, 1382, 1383, 1384, 1385, 1386, 1387, 1388, 1389, 1390, 1391, 1392, 1393, 1394, 1395,
    1396, 1397, 1398, 1399, 1400, 1401, 1402, 1403, 1404, 1405, 1406, 1407, 1408, 1409,
};
s32 target_mark_shape_3[] = {
    1410, 1411, 1412, 1413, 1414, 1415, 1416, 1417, 1418, 1419, 1420, 1421, 1422, 1423, 1424, 1425,
    1426, 1427, 1428, 1429, 1430, 1431, 1432, 1433, 1434, 1435, 1436, 1437, 1438, 1439,
};
s32 target_mark_shape_4[] = {
    1440, 1441, 1442, 1443, 1444, 1445, 1446, 1447, 1448, 1449, 1450, 1451, 1452, 1453, 1454, 1455,
    1456, 1457, 1458, 1459, 1460, 1461, 1462, 1463, 1464, 1465, 1466, 1467, 1468, 1469,
};
s32 target_mark_shape_5[] = {
    3780, 3781, 3782, 3783, 3784, 3785, 3786, 3787, 3788, 3789, 3790, 3791, 3792, 3793, 3794, 3795,
    3796, 3797, 3798, 3799, 3800, 3801, 3802, 3803, 3804, 3805, 3806, 3807, 3808, 3809, 3811, 3810,
};
s32 target_mark_shape_6[] = {
    1684, 1685, 1686, 1687, 1688, 1689, 1690, 1691, 1692, 1693, 1694, 1695, 1696, 1697, 1698, 1699,
    1700, 1701, 1702, 1703, 1704, 1705, 1706, 1707, 1708, 1709, 1710, 1711, 1712, 1713, 1715, 1714,
};
MarkShape target_mark_shapes[] = {
    { target_mark_shape_1, 30 },
    { target_mark_shape_2, 30 },
    { target_mark_shape_3, 30 },
    { target_mark_shape_4, 30 },
    { target_mark_shape_5, 32 },
    { target_mark_shape_6, 32 },
};
s32 unused_target_mark_models[] = {
    934, 936, 938, 939, 940, 941, 942, 943,
};

/* The mark closes until time is equal to length. Then it blinks. */
void target_mark_close_draw(Vec *position, s32 time, u32 length)
{
    Vec path;
    f32 growth, size;

    target_mark_style = MARK_SHAPE;
    SELECT_LAYER(layer_mark);

    time = time * target_mark_shapes[target_mark_style].count / length;
    if (time < 0)
        time = 0;
    if (time >= target_mark_shapes[target_mark_style].count) {
        if (time & 1)
            time = target_mark_shapes[target_mark_style].count - 2;
        else
            time = target_mark_shapes[target_mark_style].count - 1;
    }

    mat_push_unit();
    translate(position);
    mat_multiply(&camera.heading);
    path = *position;
    VEC_DEC(path, camera.position);
    growth = FAST_SQRT(VEC_DOT(path, path)) * MARK_GROWTH;
    size = growth + MARK_NEAR_SIZE;
    mat_scale(size, size, size);
    if (mark_room-- > 0)
        model_draw(target_mark_shapes[target_mark_style].models[time]);
    mark_count++;
    mat_pop();

    SELECT_LAYER(world_layer);
}

void target_mark_attack_draw(Enemy *enemy)
{
    s32 time = enemy->time;
    s32 length = enemy->length;

    if (target_mark_shapes[MARK_SHAPE].count * 2 < length) {
        time = time - length + target_mark_shapes[MARK_SHAPE].count * 2;
        length = target_mark_shapes[MARK_SHAPE].count;
    } else {
        time *= 2;
    }

    if (screen_display_on != 0 && enemy->unseen_time < HIDDEN_FRAMES) {
        if (MOTION_FLAGS(enemy) & MF_AIM) {
            if (time >= length)
                target_mark_close_draw(&enemy->center, time - length, length);
        } else if (MOTION_FLAGS(enemy) & MF_RECOIL) {
            if (time * 4 < length)
                target_mark_close_draw(&enemy->center, time / 2 + length, length);
        }
    }
}

void target_mark_blink_draw(Vec *position)
{
    Vec path;
    f32 size;

    SELECT_LAYER(layer_mark);
    mark_count++;

    mat_push_unit();
    translate(position);
    mat_multiply(&camera.heading);
    path = *position;
    VEC_DEC(path, camera.position);
    size = (f32)(FAST_SQRT(VEC_DOT(path, path)) * MARK_GROWTH)
        + MARK_NEAR_SIZE;
    mat_scale(size, size, size);
    if (mark_room-- > 0) {
        if (frame_count & 1)
            model_draw(MODEL_MARK_2);
        else
            model_draw(MODEL_MARK_1);
    }
    mat_pop();

    SELECT_LAYER(world_layer);
}

/* Shows the weak parts of the boss. */
void target_mark_boss_draw(Boss *boss)
{
    u32 i;

    if (!(boss->state & BOSS_DEAD)) {
        for (i = 0; i < boss->part_count; i++) {
            if (boss->parts[i].factor > 1) {
                if ((frame_count >> 3 & 1) == (i & 1))
                    target_mark_blink_draw(&boss->parts[i].place);
            }
        }
    }
}

void target_mark_boss_blink_draw(Vec *position)
{
    if (frame_count & 8)
        target_mark_blink_draw(position);
}

void target_mark_time_draw(Vec *position, s32 left, s32 length)
{
    target_mark_close_draw(position, length - left, length);
}
