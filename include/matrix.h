#ifndef MATRIX_H
#define MATRIX_H

#include "types.h"

typedef struct { f32 turn[9]; Vec pos; } Matrix;

/* The place of an object in a scene. */
typedef struct {
    Vec position;
    Angles rotation;
} Place;

extern f32 float_zero;
extern Vec vec_zero;
extern Matrix layer_unit_matrix;
extern Matrix mat_identity;
extern s32 rom_bank;

extern f64 square_root(f64);
extern f32 sin_radians(f32);
extern f32 cos_radians(f32);
extern f32 tan_radians(f32);
extern f32 sin_angle(s32);
extern f32 cos_angle(s32);
extern f32 tan_angle(s32);
extern f32 atan2_radians(f32, f32);
extern s16 atan2_angle(f32, f32);

/* These work on the current matrix, which is on the top of a stack. */
extern void mat_init(void);
extern void mat_push(void);
extern void mat_push_empty(void);
extern void mat_push_unit(void);
extern void mat_pop(void);
extern void mat_unit(void);
extern void mat_load(const Matrix *);
extern void mat_store(Matrix *);
extern void mat_multiply(const Matrix *);
extern void mat_scale(f32, f32, f32);
extern void mat_rotate_x(s32);
extern void mat_rotate_y(s32);
extern void mat_rotate_z(s32);
extern void mat_rotate_x_radians(f32);
extern void mat_rotate_y_radians(f32);
extern void mat_rotate_z_radians(f32);
extern void mat_rotate_x_sin_cos(f32, f32);
extern void mat_rotate_y_sin_cos(f32, f32);
extern void mat_rotate_z_sin_cos(f32, f32);
extern void mat_rotate_axis(Vec, s32);
extern void mat_apply(Vec, Vec *);
extern void mat_apply_xyz(f32, f32, f32, f32 *, f32 *, f32 *);
extern Matrix *mat_make_translation(f32, f32, f32);

extern void mat_rotate_zyx_radians();
extern void mat_rotate_zyx_radians_back();
extern void mat_rotate_zyx();
extern void mat_rotate_yxz(const Angles *angles);
extern void mat_rotate_yxz_back();
extern void mat_rotation_and_inverse();
extern void mat_rotation_and_inverse_radians();
extern void mat_to_yxz_radians();
extern void mat_to_yzx_radians();
extern void mat_to_zyx_radians();
extern void angles_combine_yxz();

extern Vec vec_unit(const Vec *from);
extern f32 vec_normalize(const Vec *from, Vec *to);
extern f32 vec_dot(const Vec *a, const Vec *b);
extern f32 vec_distance(const Vec *a, const Vec *b);
extern f32 vec_distance_xz(const Vec *a, const Vec *b);
extern f32 vec_distance_squared(const Vec *a, const Vec *b);
extern f32 vec_distance_xz_squared(const Vec *a, const Vec *b);
extern f32 vec_length_squared(const Vec *vector);
extern f32 vec_length(const Vec *vector);
extern void vec_to_angles();
extern void vec_aim_angles();
extern void angles_wrap();

extern void mat_face(f32, f32, f32);
extern void mat_face_inverse(f32, f32, f32);

extern f32 float_modulo(f32 value, f32 step);
extern s32 random_range(s32 low, s32 high);
extern char *number_to_text();
extern void rom_bank_select(s32 mode);

extern void model_draw_always();
extern void model_draw_prop();
extern void model_draw_far();
extern void model_draw_effect();

#define TRANSLATE(v) mat_translate((v).x, (v).y, (v).z)

#define MAT_ROTATE(rotate, angle) \
    { \
        s32 angle_ = (angle); \
        if (angle_) \
            rotate(angle_); \
    }

static __inline__ void mat_turn_x(s32 angle)
{
    if (angle)
        mat_rotate_x(angle);
}

static __inline__ void mat_turn_y(s32 angle)
{
    if (angle)
        mat_rotate_y(angle);
}

static __inline__ void mat_turn_z(s32 angle)
{
    if (angle)
        mat_rotate_z(angle);
}

#define MAT_TURN(rotation) \
    mat_turn_z((rotation).z); \
    mat_turn_y((rotation).y); \
    mat_turn_x((rotation).x)

#define MAT_TURN_BACK(rotation) \
    mat_turn_x(-(rotation).x); \
    mat_turn_y(-(rotation).y); \
    mat_turn_z(-(rotation).z)

#define ROTATE_ZYX(angles) \
    if ((angles).z) \
        mat_rotate_z((angles).z); \
    if ((angles).y) \
        mat_rotate_y((angles).y); \
    if ((angles).x) \
        mat_rotate_x((angles).x)

#endif
