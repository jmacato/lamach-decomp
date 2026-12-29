#ifndef MESH_H
#define MESH_H
/* The faces of solid things. The game tests lines against them for shots, for the ground and for the camera. */

#include "types.h"
#include "model.h"

/*
 * A map divides the space of a mesh into cells. It holds the number of cells along x, y and z and in one layer, then
 * for each cell the place of its list of face numbers, or 0. The lists follow the cells, and each ends with 0.
 * With has_wide_map, the places have 32 bits.
 */
typedef u16 ShapeMap;

#define WIDE_MAP(map) ((const s32 *)(map))

typedef struct {
    f32 radius_squared;
    f32 distance;
    u32 last : 1;
    u32 quad : 1;
    u32 material : 6;
    u32 axis : 2;
    u32 plane : 3;
    u32 hazard : 3;
    u32 : 16;
    Vec center;
    Vec normal;
    Vec vertex[4];
} MeshFace;

/* What a mesh holds in the place of face 0. Without a cell size, the map has one cell. */
typedef struct {
    f32 radius_squared;
    f32 cell_size;
    u32 : 1;
    u32 has_wide_map : 1;
    u32 : 30;
    Vec center;
    f32 reach_squared;
    f32 radius;
    f32 reach;
    Vec low, high;
    Vec exact_low, exact_high;
} MeshHead;

#define MESH_HEAD(mesh) ((const MeshHead *)(mesh))

/* The map and the mesh of a shape, and their sizes in bytes. */
#define SHAPE(name) name##_map, name##_mesh, name##_map_size, name##_mesh_size

/* One bit for each material: high holds the materials 32 to 63. */
typedef struct {
    u32 high;
    u32 low;
} MeshFilter;

/* Which faces a line can hit. The numbers below FACES_FOR_SHOTS select the faces of one material. */
enum {
    FACES_FOR_SHOTS = 13,
    FACES_FOR_ENEMIES,
    FACES_FOR_PLAYERS,
    FACES_FOR_WALKERS,
    FACES_FOR_CAMERA
};

extern const MeshFace *mesh_hit_line(const ShapeMap *map, const MeshFace *faces, const Vec *start, const Vec *step,
                                     Vec *hit, f32 *time);
extern const MeshFace *mesh_hit_line_filtered(const ShapeMap *map, const MeshFace *faces, const Vec *start,
                                              const Vec *step, Vec *hit, f32 *time, MeshFilter filter);
extern const MeshFace *mesh_hit_line_simple(const ShapeMap *map, const MeshFace *faces, const Vec *start,
                                            const Vec *step, Vec *hit, f32 *time);

extern void mesh_reflect_view(Polygon *polygons, const Vec *points, const Vec *normals, const u16 *corner_counts,
                              const Vec *position, const Angles16 *angles, u16 polygon_count, u16 corner_count,
                              f32 scale_u, f32 scale_v, f32 strength);
#endif
