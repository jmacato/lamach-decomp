#include "translate.h"
#include "mesh.h"

/* The plane number of a face tells which parts of its normal are not zero. */
enum {
    PLANE_X = 1,
    PLANE_Y = 2,
    PLANE_XY = 3,
    PLANE_Z = 4,
    PLANE_XZ = 5,
    PLANE_YZ = 6,
    PLANE_XYZ = 7
};

/* The axis along which the outline of a face is seen. */
enum { AXIS_X, AXIS_Y, AXIS_Z };

#define SHORTEST_LINE 1e-6f

extern f32 mesh_line_squared;
extern f32 mesh_hit_time;
extern const MeshFace *mesh_hit_face;
extern Vec mesh_hit_point;
extern MeshFilter mesh_filter;

static const MeshFilter mesh_filter_default = { 0, 1 };
const u32 mesh_filter_bits[32] = {
    1 << 0, 1 << 1, 1 << 2, 1 << 3, 1 << 4, 1 << 5, 1 << 6, 1 << 7,
    1 << 8, 1 << 9, 1 << 10, 1 << 11, 1 << 12, 1 << 13, 1 << 14, 1 << 15,
    1 << 16, 1 << 17, 1 << 18, 1 << 19, 1 << 20, 1 << 21, 1 << 22, 1 << 23,
    1 << 24, 1 << 25, 1 << 26, 1 << 27, 1 << 28, 1 << 29, 1 << 30, 1u << 31,
};

/* The macros below go to the next face with "continue" when the line does not hit this one. */
#define CROSS(normal_dot_step, normal_dot_start) \
    speed = normal_dot_step; \
    if (speed >= 0.0f) \
        continue; \
    time = -(normal_dot_start + face->distance) / speed; \
    if (time < 0.0f || time > 1.0f) \
        continue; \
    break

#define ALONG(axis, vector) face->normal.axis * vector->axis

#define TEST_PLANE() \
    switch (face->plane) { \
    case PLANE_XYZ: \
        CROSS(ALONG(x, step) + ALONG(y, step) + ALONG(z, step), \
              ALONG(x, start) + ALONG(y, start) + ALONG(z, start)); \
    case PLANE_X: \
        CROSS(ALONG(x, step), ALONG(x, start)); \
    case PLANE_Y: \
        CROSS(ALONG(y, step), ALONG(y, start)); \
    case PLANE_XY: \
        CROSS(ALONG(x, step) + ALONG(y, step), ALONG(x, start) + ALONG(y, start)); \
    case PLANE_Z: \
        CROSS(ALONG(z, step), ALONG(z, start)); \
    case PLANE_XZ: \
        CROSS(ALONG(x, step) + ALONG(z, step), ALONG(x, start) + ALONG(z, start)); \
    case PLANE_YZ: \
        CROSS(ALONG(y, step) + ALONG(z, step), ALONG(y, start) + ALONG(z, start)); \
    default: \
        CROSS(ALONG(x, step) + ALONG(y, step) + ALONG(z, step), \
              ALONG(x, start) + ALONG(y, start) + ALONG(z, start)); \
    }

#define TEST_SPHERE() \
    x = start->x - face->center.x; \
    y = start->y - face->center.y; \
    z = start->z - face->center.z; \
    if (x * x + y * y + z * z > (mesh_line_squared + face->radius_squared) * 2.0f) \
        continue; \
    x = time * step->x + start->x; \
    y = time * step->y + start->y; \
    z = time * step->z + start->z; \
    ax = x - face->center.x; \
    ay = y - face->center.y; \
    bx = z - face->center.z; \
    if (ax * ax + ay * ay + bx * bx > face->radius_squared) \
        continue

#define LEFT_TURN(ax, ay, bx, by) (ax * by - ay * bx)
#define RIGHT_TURN(ax, ay, bx, by) (ay * bx - ax * by)

#define TEST_CORNERS(across, up, TURN) \
    ax = vertex->across - across; \
    ay = vertex->up - up; \
    vertex++; \
    bx = vertex->across - across; \
    by = vertex->up - up; \
    vertex++; \
    side = TURN(ax, ay, bx, by); \
    cx = vertex->across - across; \
    cy = vertex->up - up; \
    if (side * TURN(bx, by, cx, cy) < 0.0f) \
        continue; \
    if (face->quad) { \
        vertex++; \
        dx = vertex->across - across; \
        dy = vertex->up - up; \
        if (side * TURN(cx, cy, dx, dy) < 0.0f) \
            continue; \
        if (side * TURN(dx, dy, ax, ay) < 0.0f) \
            continue; \
    } else { \
        if (side * TURN(cx, cy, ax, ay) < 0.0f) \
            continue; \
    } \
    break

#define TEST_OUTLINE() \
    vertex = face->vertex; \
    switch (face->axis) { \
    case AXIS_X: \
        TEST_CORNERS(y, z, LEFT_TURN); \
    case AXIS_Y: \
        TEST_CORNERS(x, z, RIGHT_TURN); \
    case AXIS_Z: \
        TEST_CORNERS(x, y, LEFT_TURN); \
    }

#define TEST_FILTER() \
    material = face->material; \
    if (material < 32) { \
        if (!(mesh_filter_bits[material] & mesh_filter.low)) \
            continue; \
    } else { \
        if (!(mesh_filter_bits[material - 32] & mesh_filter.high)) \
            continue; \
    }

void mesh_test_faces(const MeshFace *faces, const Vec *start, Vec *step)
{
    const MeshFace *face;
    const Vec *vertex;
    f32 speed, time;
    f32 x, y, z;
    f32 ax, ay, bx, by, cx, cy, dx, dy;
    f32 side;

    do {
        face = faces++;
        TEST_PLANE();
        TEST_SPHERE();
        TEST_OUTLINE();
        mesh_hit_time *= time;
        mesh_hit_face = face;
        mesh_hit_point.x = x;
        mesh_hit_point.y = y;
        mesh_hit_point.z = z;
        step->x *= time;
        step->y *= time;
        step->z *= time;
        mesh_line_squared = time * mesh_line_squared * time;
    } while (!face->last);
}

void mesh_test_face_list(const MeshFace *faces, const u16 *list, const Vec *start, Vec *step)
{
    const MeshFace *face;
    const Vec *vertex;
    f32 speed, time;
    f32 x, y, z;
    f32 ax, ay, bx, by, cx, cy, dx, dy;
    f32 side;

    do {
        face = &faces[*list++];
        TEST_PLANE();
        TEST_SPHERE();
        TEST_OUTLINE();
        mesh_hit_time *= time;
        mesh_hit_face = face;
        mesh_hit_point.x = x;
        mesh_hit_point.y = y;
        mesh_hit_point.z = z;
        step->x *= time;
        step->y *= time;
        step->z *= time;
        mesh_line_squared = time * mesh_line_squared * time;
    } while (*list);
}

void mesh_test_faces_filtered(const MeshFace *faces, const Vec *start, Vec *step)
{
    const MeshFace *face;
    const Vec *vertex;
    f32 speed, time;
    f32 x, y, z;
    f32 ax, ay, bx, by, cx, cy, dx, dy;
    f32 side;
    u32 material;

    do {
        face = faces++;
        TEST_PLANE();
        TEST_SPHERE();
        TEST_OUTLINE();
        TEST_FILTER();
        mesh_hit_time = time * mesh_hit_time;
        mesh_hit_face = face;
        mesh_hit_point.x = x;
        mesh_hit_point.y = y;
        mesh_hit_point.z = z;
        step->x = time * step->x;
        step->y = time * step->y;
        step->z = time * step->z;
        mesh_line_squared = time * mesh_line_squared * time;
    } while (!face->last);
}

void mesh_test_face_list_filtered(const MeshFace *faces, const u16 *list, const Vec *start, Vec *step)
{
    const MeshFace *face;
    const Vec *vertex;
    f32 speed, time;
    f32 x, y, z;
    f32 ax, ay, bx, by, cx, cy, dx, dy;
    f32 side;
    u32 material;

    do {
        face = &faces[*list++];
        TEST_PLANE();
        TEST_SPHERE();
        TEST_OUTLINE();
        TEST_FILTER();
        mesh_hit_time = time * mesh_hit_time;
        mesh_hit_face = face;
        mesh_hit_point.x = x;
        mesh_hit_point.y = y;
        mesh_hit_point.z = z;
        step->x = time * step->x;
        step->y = time * step->y;
        step->z = time * step->z;
        mesh_line_squared = time * mesh_line_squared * time;
    } while (*list);
}

#define SORT(low, high) \
    if (low > high) { \
        s32 swap = low; \
        low = high; \
        high = swap; \
    }

#define CLAMP(cell, count) \
    if (cell < 0) \
        cell = 0; \
    else \
        cell = cell < count ? cell : count - 1;

#define TEST_BOUNDS(axis) \
    axis = start->axis + step->axis; \
    if (start->axis < MESH_HEAD(faces)->low.axis && axis < MESH_HEAD(faces)->low.axis) \
        return 0; \
    if (start->axis > MESH_HEAD(faces)->high.axis && axis > MESH_HEAD(faces)->high.axis) \
        return 0;

/* A solid is divided into cells. The map holds, for each cell, where its list of faces starts. */
#define FIND_CELLS() \
    count_x = *map++; \
    count_y = *map++; \
    count_z = *map++; \
    layer_size = *map++; \
    dx = start->x - MESH_HEAD(faces)->low.x; \
    dy = start->y - MESH_HEAD(faces)->low.y; \
    dz = start->z - MESH_HEAD(faces)->low.z; \
    x0 = dx / size; \
    y0 = dy / size; \
    z0 = dz / size; \
    x1 = (dx + step->x) / size; \
    y1 = (dy + step->y) / size; \
    z1 = (dz + step->z) / size; \
    SORT(x0, x1) \
    SORT(y0, y1) \
    SORT(z0, z1) \
    CLAMP(x0, count_x) \
    CLAMP(y0, count_y) \
    CLAMP(z0, count_z) \
    CLAMP(x1, count_x) \
    CLAMP(y1, count_y) \
    CLAMP(z1, count_z)

#define TEST_CELLS(cells, test_list) \
    if (x0 == x1 && y0 == y1 && z0 == z1) { \
        first = cells[layer_size * z1 + count_x * y0 + x0]; \
        if (first) \
            test_list(faces, &lists[first], start, &rest); \
    } else { \
        half = size / 2.0f; \
        radius_squared = half * half * 3.0f; \
        x = MESH_HEAD(faces)->low.x; \
        y = MESH_HEAD(faces)->low.y; \
        z = MESH_HEAD(faces)->low.z; \
        for (k = z0; k <= z1; k++) { \
            layer = layer_size * k; \
            dz = start->z - (k * size + z + half); \
            for (j = y0; j <= y1; j++) { \
                dy = start->y - (j * size + y + half); \
                cell = cells + layer + count_x * j + x0; \
                for (i = x0; i <= x1; i++) { \
                    first = *cell++; \
                    if (first) { \
                        dx = start->x - (i * size + x + half); \
                        along = dx * step->x + dy * step->y + dz * step->z; \
                        outside = dx * dx + dy * dy + dz * dz - radius_squared; \
                        if ((along <= 0.0f || outside <= 0.0f) \
                            && along * along - outside * mesh_line_squared >= 0.0f) \
                            test_list(faces, &lists[first], start, &rest); \
                    } \
                } \
            } \
        } \
    }

const MeshFace *mesh_hit_line(const ShapeMap *map, const MeshFace *faces, const Vec *start, const Vec *step,
                              Vec *hit, f32 *time)
{
    Vec rest;
    f32 x, y, z, dx, dy, dz, size, half, radius_squared, along, outside;
    u32 count_x, count_y, count_z;
    s32 layer_size, x0, y0, z0, x1, y1, z1, i, j, k, first, layer;
    const u16 *lists;

    TEST_BOUNDS(x)
    TEST_BOUNDS(y)
    TEST_BOUNDS(z)
    mesh_line_squared = step->x * step->x + step->y * step->y + step->z * step->z;
    if (mesh_line_squared <= SHORTEST_LINE)
        return 0;

    rest = *step;
    mesh_hit_face = 0;
    mesh_hit_time = 1.0f;
    size = MESH_HEAD(faces)->cell_size;
    if (size == 0.0f) {
        mesh_test_faces(&faces[map[4]], start, &rest);
    } else {
        FIND_CELLS()
        if (!MESH_HEAD(faces)->has_wide_map) {
            const u16 *cell;

            lists = &map[layer_size * count_z];
            TEST_CELLS(map, mesh_test_face_list)
        } else {
            const s32 *cells;
            const s32 *cell;

            lists = (const u16 *)&WIDE_MAP(map)[layer_size * count_z];
            cells = WIDE_MAP(map);
            TEST_CELLS(cells, mesh_test_face_list)
        }
    }

    *hit = mesh_hit_point;
    *time = mesh_hit_time;
    return mesh_hit_face;
}

const MeshFace *mesh_hit_line_filtered(const ShapeMap *map, const MeshFace *faces, const Vec *start, const Vec *step,
                                       Vec *hit, f32 *time, MeshFilter filter)
{
    Vec rest;
    f32 x, y, z, dx, dy, dz, size, half, radius_squared, along, outside;
    u32 count_x, count_y, count_z;
    s32 layer_size, x0, y0, z0, x1, y1, z1, i, j, k, first, layer;
    const u16 *lists;

    TEST_BOUNDS(x)
    TEST_BOUNDS(y)
    TEST_BOUNDS(z)
    mesh_line_squared = step->x * step->x + step->y * step->y + step->z * step->z;
    if (mesh_line_squared <= SHORTEST_LINE)
        return 0;

    rest = *step;
    mesh_hit_face = 0;
    mesh_hit_time = 1.0f;
    mesh_filter = filter;
    size = MESH_HEAD(faces)->cell_size;
    if (size == 0.0f) {
        mesh_test_faces_filtered(&faces[map[4]], start, &rest);
    } else {
        FIND_CELLS()
        if (!MESH_HEAD(faces)->has_wide_map) {
            const u16 *cell;

            lists = &map[layer_size * count_z];
            TEST_CELLS(map, mesh_test_face_list_filtered)
        } else {
            const s32 *cells;
            const s32 *cell;

            lists = (const u16 *)&WIDE_MAP(map)[layer_size * count_z];
            cells = WIDE_MAP(map);
            TEST_CELLS(cells, mesh_test_face_list_filtered)
        }
    }

    *hit = mesh_hit_point;
    *time = mesh_hit_time;
    return mesh_hit_face;
}

const MeshFace *mesh_hit_line_simple(const ShapeMap *map, const MeshFace *faces, const Vec *start, const Vec *step,
                                     Vec *hit, f32 *time)
{
    Vec rest;
    f32 dx, dy, dz, size;
    u32 count_x, count_y, count_z;
    s32 layer_size, x0, y0, z0, x1, y1, z1, i, j, k, first, layer;
    const u16 *lists, *cell;

    mesh_line_squared = step->x * step->x + step->y * step->y + step->z * step->z;
    if (mesh_line_squared <= SHORTEST_LINE)
        return 0;

    rest = *step;
    mesh_hit_face = 0;
    mesh_hit_time = 1.0f;
    size = MESH_HEAD(faces)->cell_size;
    if (size == 0.0f) {
        mesh_test_faces_filtered(&faces[map[4]], start, &rest);
    } else {
        FIND_CELLS()
        lists = &map[layer_size * count_z];
        if (x0 == x1 && y0 == y1 && z0 == z1) {
            first = map[layer_size * z1 + count_x * y0 + x0];
            if (first)
                mesh_test_face_list(faces, &lists[first], start, &rest);
        } else {
            for (k = z0; k <= z1; k++) {
                layer = layer_size * k;
                for (j = y0; j <= y1; j++) {
                    cell = map + layer + count_x * j + x0;
                    for (i = x0; i <= x1; i++) {
                        first = *cell++;
                        if (first)
                            mesh_test_face_list(faces, &lists[first], start, &rest);
                    }
                }
            }
        }
    }

    *hit = mesh_hit_point;
    *time = mesh_hit_time;
    return mesh_hit_face;
}
