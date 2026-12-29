#include "translate.h"
#include "matrix.h"
#include "vector.h"

/* The matrix functions have the order of the calls in their names. The _back functions undo the rotation. */

#define TWO_PI 6.283185306

void mat_rotate_vector_back(const Vec *rotation)
{
    f32 length = square_root(rotation->x * rotation->x + rotation->y * rotation->y +
                             rotation->z * rotation->z);
    Vec axis;

    if (length < 0.0001)
        return;
    axis.x = rotation->x / length;
    axis.y = rotation->y / length;
    axis.z = rotation->z / length;
    mat_rotate_axis(axis, TO_ANGLE(-length));
}

void mat_rotate_vector(const Vec *rotation)
{
    f32 length = square_root(rotation->x * rotation->x + rotation->y * rotation->y +
                             rotation->z * rotation->z);
    Vec axis;

    if (length < 0.0001)
        return;
    axis.x = rotation->x / length;
    axis.y = rotation->y / length;
    axis.z = rotation->z / length;
    mat_rotate_axis(axis, TO_ANGLE(length));
}

void rotation_vector_wrap(Vec *rotation)
{
    f32 length = square_root(rotation->x * rotation->x + rotation->y * rotation->y +
                             rotation->z * rotation->z);

    if (length > TWO_PI) {
        length = (length - (s32)(length / TWO_PI) * TWO_PI) / length;
        rotation->x *= length;
        rotation->y *= length;
        rotation->z *= length;
    }
}

void mat_rotate_zyx_radians(const Vec *angles)
{
    MAT_ROTATE(mat_rotate_z, TO_ANGLE(angles->z));
    MAT_ROTATE(mat_rotate_y, TO_ANGLE(angles->y));
    MAT_ROTATE(mat_rotate_x, TO_ANGLE(angles->x));
}

void mat_rotate_zyx_radians_back(const Vec *angles)
{
    MAT_ROTATE(mat_rotate_x, TO_ANGLE(-angles->x));
    MAT_ROTATE(mat_rotate_y, TO_ANGLE(-angles->y));
    MAT_ROTATE(mat_rotate_z, TO_ANGLE(-angles->z));
}

void mat_rotate_zyx(const Angles *angles)
{
    MAT_ROTATE(mat_rotate_z, angles->z);
    MAT_ROTATE(mat_rotate_y, angles->y);
    MAT_ROTATE(mat_rotate_x, angles->x);
}

void mat_rotate_zyx_back(const Angles *angles)
{
    MAT_ROTATE(mat_rotate_x, -angles->x);
    MAT_ROTATE(mat_rotate_y, -angles->y);
    MAT_ROTATE(mat_rotate_z, -angles->z);
}

void mat_rotate_yxz(const Angles *angles)
{
    MAT_ROTATE(mat_rotate_y, angles->y);
    MAT_ROTATE(mat_rotate_x, angles->x);
    MAT_ROTATE(mat_rotate_z, angles->z);
}

void mat_rotate_yxz_back(const Angles *angles)
{
    MAT_ROTATE(mat_rotate_z, -angles->z);
    MAT_ROTATE(mat_rotate_x, -angles->x);
    MAT_ROTATE(mat_rotate_y, -angles->y);
}

void mat_rotation_and_inverse(const Angles *angles, Matrix *matrix, Matrix *inverse)
{
    mat_push_unit();
    MAT_ROTATE(mat_rotate_z, angles->z);
    MAT_ROTATE(mat_rotate_y, angles->y);
    MAT_ROTATE(mat_rotate_x, angles->x);
    mat_store(matrix);
    mat_unit();
    MAT_ROTATE(mat_rotate_x, -angles->x);
    MAT_ROTATE(mat_rotate_y, -angles->y);
    MAT_ROTATE(mat_rotate_z, -angles->z);
    mat_store(inverse);
    mat_pop();
}

void mat_rotation_and_inverse_radians(const Vec *angles, Matrix *matrix, Matrix *inverse)
{
    mat_push_unit();
    MAT_ROTATE(mat_rotate_z, TO_ANGLE(angles->z));
    MAT_ROTATE(mat_rotate_y, TO_ANGLE(angles->y));
    MAT_ROTATE(mat_rotate_x, TO_ANGLE(angles->x));
    mat_store(matrix);
    mat_unit();
    MAT_ROTATE(mat_rotate_x, TO_ANGLE(-angles->x));
    MAT_ROTATE(mat_rotate_y, TO_ANGLE(-angles->y));
    MAT_ROTATE(mat_rotate_z, TO_ANGLE(-angles->z));
    mat_store(inverse);
    mat_pop();
}

static __inline__ f32 absolute(f32 x)
{
    f64 result = __builtin_fabs(x);

    return result;
}

Vec rotation_vector_axis_x = { 1.0f, 0.0f, 0.0f };
Vec rotation_vector_axis_y = { 0.0f, 1.0f, 0.0f };
Vec rotation_vector_axis_z = { 0.0f, 0.0f, 1.0f };

void mat_to_rotation_vector(const Matrix *matrix, Vec *out)
{
    Vec x, y, z, axis;
    Vec x_move, y_move, z_move, xz_move, yz_move;
    Vec from, to, normal;
    f32 cosine, angle;

    if (matrix) {
        mat_push_empty();
        mat_load(matrix);
    }
    mat_apply(rotation_vector_axis_x, &x);
    mat_apply(rotation_vector_axis_y, &y);
    mat_apply(rotation_vector_axis_z, &z);
    VEC_SUB(x_move, x, rotation_vector_axis_x);
    VEC_SUB(y_move, y, rotation_vector_axis_y);
    VEC_SUB(z_move, z, rotation_vector_axis_z);
    VEC_SUB(xz_move, x_move, z_move);
    VEC_SUB(yz_move, y_move, z_move);
    from.x = xz_move.x + yz_move.x;
    from.y = xz_move.y + yz_move.y;
    from.z = xz_move.z + yz_move.z;
    from = vec_unit(&from);
    mat_apply(from, &to);
    cosine = vec_dot(&from, &to);
    normal.x = from.y * to.z - from.z * to.y;
    normal.y = from.z * to.x - from.x * to.z;
    normal.z = from.x * to.y - from.y * to.x;
    axis = vec_unit(&normal);
    angle = -atan2_radians(vec_dot(&normal, &axis), cosine);
    if (absolute(angle) > 3.139)
        angle *= 0.999;
    out->x = angle * axis.x;
    out->y = angle * axis.y;
    out->z = angle * axis.z;
    if (matrix)
        mat_pop();
}

Vec yxz_axis_y = { 0.0f, 1.0f, 0.0f };
Vec yxz_axis_z = { 0.0f, 0.0f, 1.0f };

void mat_to_yxz_radians(const Matrix *matrix, Vec *out)
{
    Vec up, front, up_turned, front_turned, up_final, front_final;
    f32 x, y, z;

    if (matrix) {
        mat_push_empty();
        mat_load(matrix);
    }
    mat_apply(yxz_axis_y, &up);
    mat_apply(yxz_axis_z, &front);
    y = atan2_radians(-front.x, front.z);
    mat_push_unit();
    if (-y != 0.0f)
        mat_rotate_y_radians(-y);
    mat_apply(up, &up_turned);
    mat_apply(front, &front_turned);
    x = atan2_radians(front_turned.y, front_turned.z);
    mat_pop();
    mat_push_unit();
    if (-x != 0.0f)
        mat_rotate_x_radians(-x);
    mat_apply(up_turned, &up_final);
    mat_apply(front_turned, &front_final);
    z = atan2_radians(up_final.x, up_final.y);
    mat_pop();
    out->x = x;
    out->y = y;
    out->z = z;
    if (matrix)
        mat_pop();
}

void angles_combine_yxz(const Angles *first, const Angles *second, Angles *out)
{
    Vec radians;

    mat_push_unit();
    mat_rotate_yxz(first);
    mat_rotate_yxz(second);
    mat_to_yxz_radians(0, &radians);
    out->x = TO_ANGLE(radians.x);
    out->y = TO_ANGLE(radians.y);
    out->z = TO_ANGLE(radians.z);
    mat_pop();
}

Vec yzx_axis_x = { 1.0f, 0.0f, 0.0f };
Vec yzx_axis_z = { 0.0f, 0.0f, 1.0f };

void mat_to_yzx_radians(const Matrix *matrix, Vec *out)
{
    Vec side, front, side_turned, front_turned, side_final, front_final;
    f32 x, y, z;

    if (matrix) {
        mat_push_empty();
        mat_load(matrix);
    }
    mat_apply(yzx_axis_x, &side);
    mat_apply(yzx_axis_z, &front);
    y = atan2_radians(side.z, side.x);
    mat_push_unit();
    if (-y != 0.0f)
        mat_rotate_y_radians(-y);
    mat_apply(side, &side_turned);
    mat_apply(front, &front_turned);
    z = atan2_radians(-side_turned.y, side_turned.x);
    mat_pop();
    mat_push_unit();
    if (-z != 0.0f)
        mat_rotate_z_radians(-z);
    mat_apply(front_turned, &front_final);
    x = atan2_radians(front_final.y, front_final.z);
    mat_pop();
    out->x = x;
    out->y = y;
    out->z = z;
    if (matrix)
        mat_pop();
}

Vec zyx_axis_x = { 1.0f, 0.0f, 0.0f };
Vec zyx_axis_z = { 0.0f, 0.0f, 1.0f };

void mat_to_zyx_radians(const Matrix *matrix, Vec *out)
{
    Vec side, front, side_turned, front_turned, side_final, front_final;
    f32 x, y, z;

    if (matrix) {
        mat_push_empty();
        mat_load(matrix);
    }
    mat_apply(zyx_axis_x, &side);
    mat_apply(zyx_axis_z, &front);
    z = atan2_radians(-side.y, side.x);
    mat_push_unit();
    if (-z != 0.0f)
        mat_rotate_z_radians(-z);
    mat_apply(side, &side_turned);
    mat_apply(front, &front_turned);
    y = atan2_radians(side_turned.z, side_turned.x);
    mat_pop();
    mat_push_unit();
    if (-y != 0.0f)
        mat_rotate_y_radians(-y);
    mat_apply(front_turned, &front_final);
    x = atan2_radians(front_final.y, front_final.z);
    mat_pop();
    out->x = x;
    out->y = y;
    out->z = z;
    if (matrix)
        mat_pop();
}

Vec heading_axis_y = { 0.0f, 1.0f, 0.0f };
Vec heading_axis_z = { 0.0f, 0.0f, 1.0f };

f32 mat_to_heading(const Matrix *matrix)
{
    Vec up, front, up_turned, front_turned, up_final, front_final;
    f32 angle;

    if (matrix) {
        mat_push_empty();
        mat_load(matrix);
        mat_apply(heading_axis_z, &front);
        angle = atan2_radians(-front.x, front.z);
        mat_pop();
    } else {
        mat_apply(heading_axis_z, &front);
        angle = atan2_radians(-front.x, front.z);
    }
    return angle;
}
