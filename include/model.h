#ifndef MODEL_H
#define MODEL_H
/* Models in the form of the graphics board: a run of polygons, each with its own vertices after it. */

#include "types.h"
#include "matrix.h"

/* A size without a sign: 2^e * (1 + f / 1024), with the signed exponent e in bits 10 to 15 and f in bits 0 to 9. */
typedef u16 ShortFloat;

/* A row of the model table: the word address in the memory of the chip, and a ShortFloat. Radius 0 is always seen. */
typedef struct {
    s32 address;
    s32 radius;
} ModelEntry;

/* The position counts 1/2048, and the normal 1/128. u and v count 1/8 texel. */
typedef struct {
    s32 x : 24, normal_x : 8;
    s32 y : 24, normal_y : 8;
    s32 z : 24, normal_z : 8;
    u16 u, v;
} Vertex;

/* Its own vertices follow. The normal has 22 bits of fraction. */
typedef struct {
    u32 shine : 6, : 1, number : 15, flags : 10;
    s32 normal_x : 24;
    u32 surface : 8;
    s32 normal_y : 24;
    u32 pattern : 8;
    s32 normal_z : 24;
    u32 size : 8;
    u32 color : 24, column : 8;
    s32 detail : 24;
    u32 row : 8;
    u32 mode;
} Polygon;

/* A pointer that walks over a model: polygons and their vertices. */
typedef union {
    Polygon *polygon;
    Vertex *vertex;
} ModelPart;

/* The vertices of a polygon come after it, and the next polygon comes after the last vertex. */
#define POLYGON_VERTICES(polygon) ((Vertex *)((polygon) + 1))
#define NEXT_POLYGON(vertices_end) ((Polygon *)(vertices_end))
#define SKIP_POLYGON(polygon, count) (polygon++, polygon = NEXT_POLYGON((Vertex *)polygon + (count)))

/* flags. The first four bits take the vertices 0 to 3 from the polygon before. */
enum {
    POLYGON_SHARED = 0xF,
    POLYGON_SMOOTH_EDGES = 0x10,
    POLYGON_QUAD = 0x40,
    POLYGON_SHINES = 0x80
};

/* surface */
enum {
    SURFACE_ALWAYS = 1,
    SURFACE_RGB = 2,
    SURFACE_LAST = 4,
    SURFACE_SMOOTH = 8,
    SURFACE_DOUBLE_SIDED = 0x10,
    SURFACE_FIXED_LIGHT = 0x20,
    SURFACE_WHOLE_TEXELS = 0x40,
    SURFACE_EDGE_FADE = 0x80
};

/* pattern */
enum { PATTERN_MIRROR_V = 1, PATTERN_MIRROR_U = 2, PATTERN_FINE = 0x10 };

/* size: 32 << n texels */
#define SIZE_HEIGHT(size) ((size) & 7)
#define SIZE_WIDTH(size) (((size) >> 3) & 7)
enum { SIZE_JOIN_V = 0x40, SIZE_JOIN_U = 0x80 };

/* column and row: the place of the texture */
enum { COLUMN_PAGE = 0x40, COLUMN_SCALED_COLOR = 0x80 };
#define TEXTURE_X(column, row) (((column) & 0x3F) << 1 | (row) >> 7)
#define TEXTURE_Y(row) ((row) & 0x7F)

/* mode */
#define MODE_BLEND        7
#define MODE_IN_FRONT     0x10
#define MODE_SHINE_WIDTH  0x60
#define MODE_FORMAT       0x380
#define MODE_TEXTURED     0x400
#define MODE_FOG          0xF800
#define MODE_UNLIT        0x10000
#define MODE_SECOND_LAYER 0x20000
#define MODE_ALPHA        0xFC0000
#define MODE_CUT          0x80000000

/* A place in the texture memory, in steps of 32 texels. */
typedef struct {
    u32 kind : 8, deep : 1, half : 2, page : 1, height : 3, width : 3, y : 7, x : 7;
} TexturePlace;

/* Loads a texture of the video ROM: its word address, a TexturePlace, and (words + 1) * 8 + 4. */
typedef struct {
    s32 source;
    s32 place;
    u32 size;
} TextureLoad;

extern const ModelEntry model_table[];

extern s32 shape_memory_next;

/* The simple shapes that the program makes itself. A trail and the flame have 40 steps. */
enum {
    SHAPE_BACKDROP,
    SHAPE_YELLOW_CUBE,
    SHAPE_CYAN_CUBE,
    SHAPE_GREEN_BALL,
    SHAPE_ORANGE_BALL,
    SHAPE_RED_BALL,
    SHAPE_CREAM_BALL,
    SHAPE_RED_FLOOR,
    SHAPE_GRAY_WALL,
    SHAPE_GRAY_FLOOR,
    SHAPE_GREEN_FLOOR,
    SHAPE_BLUE_FLOOR,
    SHAPE_DARK_RED_FLOOR,
    SHAPE_RED_SPOT,
    SHAPE_ORANGE_TRAIL = 20,
    SHAPE_BLUE_TRAIL = 60,
    SHAPE_BLUE_BEAM = 100,
    SHAPE_ORANGE_BEAM,
    SHAPE_YELLOW_BEAM,
    SHAPE_GREEN_BEAM,
    SHAPE_GREEN_TRAIL = 120,
    SHAPE_FLAME = 160,
    SHAPE_COUNT = 200
};
extern s32 shape_addresses[];

extern void shape_memory_reset(void);
extern void shape_memory_release(void);
extern s32 shape_upload();
extern s32 shapes_create_step();

extern s32 shape_create_yellow_cube(void);
extern s32 shape_create_cyan_cube(void);
extern s32 shape_create_green_ball(void);
extern s32 shape_create_red_ball(void);
extern s32 shape_create_orange_ball(void);
extern s32 shape_create_cream_ball(void);

extern void model_node_init(void);
extern void model_node_collect(void);
extern s32 model_node_alloc(void);
extern void model_node_set_matrix();
extern void model_node_free();
extern void model_node_draw();
extern void model_node_draw_effect();
extern void model_node_move(s32 node, Matrix *matrix, const Vec *offset);
#endif
