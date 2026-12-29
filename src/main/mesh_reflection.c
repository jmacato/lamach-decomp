#include "translate.h"
#include "fast_sqrt.h"
#include "camera.h"
#include "model.h"
#include "mesh.h"
#include "vector.h"

#define TEXTURE_UNITS 8.0f

/* Gives a mesh the texture coordinates of the surroundings that its surface reflects. */
void mesh_reflect_view(Polygon *polygons, const Vec *points, const Vec *normals, const u16 *corner_counts,
                       const Vec *position, const Angles16 *angles, u16 polygon_count, u16 corner_count,
                       f32 scale_u, f32 scale_v, f32 strength)
{
    Vec eye;
    Vec facing;
    Matrix matrix;
    Polygon *polygon;
    const u16 *count;
    const Vec *point;
    const Vec *normal;
    f32 center_u, center_v;
    u16 u, v;
    f32 x, y, z, length;
    s32 i, j;

    mat_push_unit();
    mat_translate(position->x, position->y, position->z);
    if (angles->z)
        mat_rotate_z(angles->z);
    if (angles->y)
        mat_rotate_y(angles->y);
    if (angles->x)
        mat_rotate_x(angles->x);
    mat_store(&matrix);

    polygon = polygons;
    count = corner_counts;
    point = points;
    normal = normals;
    VEC_SUB(eye, matrix.pos, camera.position);
    center_u = scale_u;
    center_v = scale_v;

    for (i = 0; i < polygon_count; i++, count++) {
        Vertex *corner = POLYGON_VERTICES(polygon);

        if (VEC_DOT(camera_direction, *normal) < 0.0f) {
            for (j = 0; j < *count; j++, point++, normal++, corner++) {
                x = point->x * matrix.turn[0] + point->y * matrix.turn[3] + point->z * matrix.turn[6] + eye.x;
                y = point->x * matrix.turn[1] + point->y * matrix.turn[4] + point->z * matrix.turn[7] + eye.y;
                z = point->x * matrix.turn[2] + point->y * matrix.turn[5] + point->z * matrix.turn[8] + eye.z;
                facing.x = normal->x * matrix.turn[0] + normal->y * matrix.turn[3] + normal->z * matrix.turn[6];
                facing.y = normal->x * matrix.turn[1] + normal->y * matrix.turn[4] + normal->z * matrix.turn[7];
                facing.z = normal->x * matrix.turn[2] + normal->y * matrix.turn[5] + normal->z * matrix.turn[8];

                length = (x * facing.x + y * facing.y + z * facing.z) * strength;
                x = length * facing.x + x;
                y = length * facing.y + y;
                z = length * facing.z + z;

                length = FAST_SQRT(x * x + y * y + z * z);
                if (length != float_zero) {
                    z /= length;
                    if (z > 0.0f) {
                        z = 1.0f - z;
                        x /= length;
                        x *= z;
                        y /= length;
                        y = -y;
                        y *= z;
                    } else {
                        if (z < 0.0f)
                            z = z + 1.0f;
                        else
                            z = 1.0f;
                        x /= length;
                        x *= z;
                        y /= length;
                        y = -y;
                        y *= z;
                    }
                } else {
                    x = y = float_zero;
                }

                u = (u32)((scale_u * x + center_u) * TEXTURE_UNITS);
                corner->u = u;
                v = (u32)((scale_v * y + center_v) * TEXTURE_UNITS);
                corner->v = v;
            }
        } else {
            point += *count;
            normal += *count;
            corner += *count;
        }
        polygon = (Polygon *)corner;
    }
    mat_pop();
}
