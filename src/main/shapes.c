#include "translate.h"
#include "render.h"

/* The words of a Vertex and of a Polygon with its vertices. */
typedef struct {
    s32 x, y, z;
    s32 texture_place;
} Point;

typedef struct {
    s32 kind;
    s32 normal_x, normal_y, normal_z;
    s32 color;
    s32 texture;
    s32 mode;
    Point points[4];
} Quad;

typedef struct {
    s32 kind;
    s32 normal_x, normal_y, normal_z;
    s32 color;
    s32 texture;
    s32 mode;
    Point points[3];
} Triangle;

typedef struct { Quad sides[6]; } Cube;
typedef struct { Triangle bottom; Quad sides[6]; Triangle top; } Slice;
typedef struct { Slice slices[8]; } Ball;
typedef struct { Quad sides[8]; } Trail;
typedef struct { Quad halves[2]; } Hexagon;

enum {
    FACE_COLOR = SURFACE_ALWAYS | SURFACE_RGB,
    FACE_SHEET = FACE_COLOR | SURFACE_DOUBLE_SIDED | SURFACE_FIXED_LIGHT
};

#define MODE_DRAW 0x4000000

/* How much of the fog the face takes, from 0 to 16, and how solid it is, from 0 to 32. */
#define FOG(share) ((share) << 11)
#define ALPHA(alpha) (((alpha) & 63) << 18)

#define MODE_SOLID (MODE_DRAW | ALPHA(32) | FOG(8))
#define MODE_BRIGHT (MODE_DRAW | ALPHA(32) | MODE_UNLIT | FOG(1))
#define MODE_GLASS(alpha) (MODE_DRAW | MODE_UNLIT | FOG(1) | ALPHA(alpha))

/* The upper 24 bits of a coordinate are a number with 11 fraction bits. The lower 8 bits are the normal. */
#define FIXED(x) ((s32)((x) * 2048.0f) << 8)
#define POINT(x, y, z, nx, ny, nz) \
    { FIXED(x) | ((nx) & 255), FIXED(y) | ((ny) & 255), FIXED(z) | ((nz) & 255), 0 }
#define COLOR(r, g, b) (((s32)((r) * 255.0f) << 16 | (s32)((g) * 255.0f) << 8 | (s32)((b) * 255.0f)) << 8)

#define HEAD(flags, nx, ny, nz, color, mode) \
    1 << 10 | POLYGON_QUAD, (nx) << 30 | (flags), (ny) << 30, (nz) << 30, color, 0x400000, mode
#define CUBE_HEAD(number, flags, nx, ny, nz, color) \
    (number) << 10 | POLYGON_QUAD, (nx) << 30 | (flags), (ny) << 30, (nz) << 30, color, 0x100000, \
    ALPHA(32) | MODE_UNLIT | FOG(16)

#define CUBE(color) {{ \
    { \
        CUBE_HEAD(1, FACE_COLOR, -1, 0, 0, color), { \
            POINT(-5, -5, 5, -128, 0, 0), \
            POINT(-5, 5, 5, -128, 0, 0), \
            POINT(-5, 5, -5, -128, 0, 0), \
            POINT(-5, -5, -5, -128, 0, 0), \
        } \
    }, \
    { \
        CUBE_HEAD(2, FACE_COLOR, 0, 0, -1, color), { \
            POINT(-5, -5, -5, 0, 0, -127), \
            POINT(-5, 5, -5, 0, 0, -127), \
            POINT(5, 5, -5, 0, 0, -127), \
            POINT(5, -5, -5, 0, 0, -127), \
        } \
    }, \
    { \
        CUBE_HEAD(3, FACE_COLOR, 1, 0, 0, color), { \
            POINT(5, -5, -5, 127, 0, 0), \
            POINT(5, 5, -5, 127, 0, 0), \
            POINT(5, 5, 5, 127, 0, 0), \
            POINT(5, -5, 5, 127, 0, 0), \
        } \
    }, \
    { \
        CUBE_HEAD(4, FACE_COLOR, 0, 0, 1, color), { \
            POINT(5, -5, 5, 0, 0, 127), \
            POINT(5, 5, 5, 0, 0, 127), \
            POINT(-5, 5, 5, 0, 0, 127), \
            POINT(-5, -5, 5, 0, 0, 127), \
        } \
    }, \
    { \
        CUBE_HEAD(5, FACE_COLOR, 0, -1, 0, color), { \
            POINT(5, -5, 5, 0, -128, 0), \
            POINT(-5, -5, 5, 0, -128, 0), \
            POINT(-5, -5, -5, 0, -128, 0), \
            POINT(5, -5, -5, 0, -128, 0), \
        } \
    }, \
    { \
        CUBE_HEAD(6, FACE_COLOR | SURFACE_LAST, 0, 1, 0, color), { \
            POINT(-5, 5, 5, 0, 127, 0), \
            POINT(5, 5, 5, 0, 127, 0), \
            POINT(5, 5, -5, 0, 127, 0), \
            POINT(-5, 5, -5, 0, 127, 0), \
        } \
    }, \
}}

#define SEND(address, data) \
    address = shape_memory_next; \
    polygons_send(&data, address, sizeof(data) / 4); \
    shape_memory_next += sizeof(data) / 4

extern s32 *shape_blue_model;
extern s32 *shape_blue_model_end;
extern Quad shape_backdrop;
extern Quad shape_pane;
extern Trail shape_trails[40];
extern Hexagon shape_disc;
extern Hexagon shape_spot;
extern Quad shape_wall;
extern Quad shape_floor;
extern Quad shape_beam;

const Cube shape_yellow_cube = CUBE(0xFFE04000);
const Cube shape_cyan_cube = CUBE(0x40E0FF00);
const Ball shape_green_ball = {
#include "assets/000DC358.inc"
};
const Ball shape_orange_ball = {
#include "assets/000DD958.inc"
};
const Ball shape_red_ball = {
#include "assets/000DEF58.inc"
};
const Ball shape_cream_ball = {
#include "assets/000E0558.inc"
};

s32 shape_create_yellow_cube(void)
{
    s32 address;

    SEND(address, shape_yellow_cube);
    return address;
}

s32 shape_create_cyan_cube(void)
{
    s32 address;

    SEND(address, shape_cyan_cube);
    return address;
}

s32 shape_create_green_ball(void)
{
    s32 address;

    SEND(address, shape_green_ball);
    return address;
}

s32 shape_create_red_ball(void)
{
    s32 address;

    SEND(address, shape_red_ball);
    return address;
}

s32 shape_create_orange_ball(void)
{
    s32 address;

    SEND(address, shape_orange_ball);
    return address;
}

s32 shape_create_cream_ball(void)
{
    s32 address;

    SEND(address, shape_cream_ball);
    return address;
}

s32 shape_create_backdrop(s32 replace, s32 old_address, f32 red, f32 green, f32 blue)
{
    s32 address;
    Quad quad = {
        HEAD(FACE_COLOR | SURFACE_LAST | SURFACE_FIXED_LIGHT, 0, 0, -1, COLOR(red, green, blue), MODE_BRIGHT), {
            POINT(3616, -3616, 0, 127, 0, -127),
            POINT(-3616, -3616, 0, 127, 0, -127),
            POINT(-3616, 3616, 0, 127, 0, -127),
            POINT(3616, 3616, 0, 127, 0, -127),
        }
    };

    shape_backdrop = quad;
    if (replace == 0) {
        SEND(address, shape_backdrop);
    } else {
        address = old_address;
        polygons_send(&shape_backdrop, address, sizeof(shape_backdrop) / 4);
    }
    return address;
}

s32 shape_create_pane(f32 red, f32 green, f32 blue, s32 alpha)
{
    s32 address;
    Quad quad = {
        HEAD(FACE_SHEET | SURFACE_LAST, 0, 0, -1, COLOR(red, green, blue), MODE_GLASS(alpha)), {
            POINT(1, -1, 0, 127, 0, -127),
            POINT(-1, -1, 0, 127, 0, -127),
            POINT(-1, 1, 0, 127, 0, -127),
            POINT(1, 1, 0, 127, 0, -127),
        }
    };

    shape_pane = quad;
    SEND(address, shape_pane);
    return address;
}

s32 shape_create_trail(f32 red, f32 green, f32 blue, s32 alpha, s32 index)
{
    s32 address;
    s32 half = alpha / 2;
    Trail trail = {{
        {
            HEAD(FACE_SHEET, 0, 1, 0, COLOR(red, green, blue), MODE_GLASS(alpha)), {
                POINT(-1, 1, 0, 127, 127, 0),
                POINT(1, 1, 0, 127, 127, 0),
                POINT(1, 1, 1, 127, 127, 0),
                POINT(-1, 1, 1, 127, 127, 0),
            }
        },
        {
            HEAD(FACE_SHEET, 0, -1, 0, COLOR(red, green, blue), MODE_GLASS(alpha)), {
                POINT(-1, -1, 0, 127, -127, 0),
                POINT(1, -1, 0, 127, -127, 0),
                POINT(1, -1, 1, 127, -127, 0),
                POINT(-1, -1, 1, 127, -127, 0),
            }
        },
        {
            HEAD(FACE_SHEET, 1, 0, 0, COLOR(red, green, blue), MODE_GLASS(alpha)), {
                POINT(1, 1, 0, 127, 0, 0),
                POINT(1, -1, 0, 127, 0, 0),
                POINT(1, -1, 1, 127, 0, 0),
                POINT(1, 1, 1, 127, 0, 0),
            }
        },
        {
            HEAD(FACE_SHEET, -1, 0, 0, COLOR(red, green, blue), MODE_GLASS(alpha)), {
                POINT(-1, 1, 0, 127, 0, 0),
                POINT(-1, -1, 0, 127, 0, 0),
                POINT(-1, -1, 1, 127, 0, 0),
                POINT(-1, 1, 1, 127, 0, 0),
            }
        },
        {
            HEAD(FACE_SHEET, 0, 1, 0, COLOR(red, green, blue), MODE_GLASS(half)), {
                POINT(-1, 1, 0, 127, 127, 0),
                POINT(1, 1, 0, 127, 127, 0),
                POINT(1, 1, 2, 127, 127, 0),
                POINT(-1, 1, 2, 127, 127, 0),
            }
        },
        {
            HEAD(FACE_SHEET, 0, -1, 0, COLOR(red, green, blue), MODE_GLASS(half)), {
                POINT(-1, -1, 0, 127, -127, 0),
                POINT(1, -1, 0, 127, -127, 0),
                POINT(1, -1, 2, 127, -127, 0),
                POINT(-1, -1, 2, 127, -127, 0),
            }
        },
        {
            HEAD(FACE_SHEET, 1, 0, 0, COLOR(red, green, blue), MODE_GLASS(half)), {
                POINT(1, 1, 0, 127, 0, 0),
                POINT(1, -1, 0, 127, 0, 0),
                POINT(1, -1, 2, 127, 0, 0),
                POINT(1, 1, 2, 127, 0, 0),
            }
        },
        {
            HEAD(FACE_SHEET | SURFACE_LAST, -1, 0, 0, COLOR(red, green, blue), MODE_GLASS(half)), {
                POINT(-1, 1, 0, 127, 0, 0),
                POINT(-1, -1, 0, 127, 0, 0),
                POINT(-1, -1, 2, 127, 0, 0),
                POINT(-1, 1, 2, 127, 0, 0),
            }
        },
    }};

    shape_trails[index] = trail;
    SEND(address, shape_trails[index]);
    return address;
}

s32 shape_create_disc(f32 red, f32 green, f32 blue, f32 size, s32 alpha)
{
    s32 address;
    Hexagon hexagon = {{
        {
            HEAD(FACE_SHEET, 0, 0, -1, COLOR(red, green, blue), MODE_GLASS(alpha)), {
                POINT(size * 1.6, 0, 0, 127, 0, -127),
                POINT(-size * 1.6, 0, 0, 127, 0, -127),
                POINT(-size, size * 1.2, 0, 127, 0, -127),
                POINT(size, size * 1.2, 0, 127, 0, -127),
            }
        },
        {
            HEAD(FACE_SHEET | SURFACE_LAST, 0, 0, -1, COLOR(red, green, blue), MODE_GLASS(alpha)), {
                POINT(size, -size * 1.2, 0, 127, 0, -127),
                POINT(-size, -size * 1.2, 0, 127, 0, -127),
                POINT(-size * 1.6, 0, 0, 127, 0, -127),
                POINT(size * 1.6, 0, 0, 127, 0, -127),
            }
        },
    }};

    shape_disc = hexagon;
    SEND(address, shape_disc);
    return address;
}

s32 shape_create_spot(f32 red, f32 green, f32 blue, f32 size, s32 alpha)
{
    s32 address;
    Hexagon hexagon = {{
        {
            HEAD(FACE_SHEET | SURFACE_EDGE_FADE, 0, 0, -1, COLOR(red, green, blue), MODE_GLASS(alpha)), {
                POINT(size * 1.6, 0, 0, 127, 0, -127),
                POINT(-size * 1.6, 0, 0, 127, 0, -127),
                POINT(-size, size * 1.2, 0, 127, 0, -127),
                POINT(size, size * 1.2, 0, 127, 0, -127),
            }
        },
        {
            HEAD(FACE_SHEET | SURFACE_LAST | SURFACE_EDGE_FADE, 0, 0, -1, COLOR(red, green, blue),
                 MODE_GLASS(alpha)), {
                POINT(size, -size * 1.2, 0, 127, 0, -127),
                POINT(-size, -size * 1.2, 0, 127, 0, -127),
                POINT(-size * 1.6, 0, 0, 127, 0, -127),
                POINT(size * 1.6, 0, 0, 127, 0, -127),
            }
        },
    }};

    shape_spot = hexagon;
    SEND(address, shape_spot);
    return address;
}

s32 shape_create_wall(f32 red, f32 green, f32 blue)
{
    s32 address;
    Quad quad = {
        HEAD(FACE_COLOR | SURFACE_LAST | SURFACE_SMOOTH, 0, 0, -1, COLOR(red, green, blue), MODE_SOLID), {
            POINT(10, -10, 0, 0, 0, -127),
            POINT(-10, -10, 0, 0, 0, -127),
            POINT(-10, 10, 0, 0, 0, -127),
            POINT(10, 10, 0, 0, 0, -127),
        }
    };

    shape_wall = quad;
    SEND(address, shape_wall);
    return address;
}

s32 shape_create_floor(f32 red, f32 green, f32 blue)
{
    s32 address;
    Quad quad = {
        HEAD(FACE_COLOR | SURFACE_LAST | SURFACE_SMOOTH, 0, 1, 0, COLOR(red, green, blue), MODE_SOLID), {
            POINT(10, 0, -10, 0, 127, 0),
            POINT(10, 0, 10, 0, 127, 0),
            POINT(-10, 0, 10, 0, 127, 0),
            POINT(-10, 0, -10, 0, 127, 0),
        }
    };

    shape_floor = quad;
    SEND(address, shape_floor);
    return address;
}

s32 shape_create_beam(f32 red, f32 green, f32 blue, s32 alpha)
{
    s32 address;
    Quad quad = {
        HEAD(FACE_SHEET | SURFACE_LAST | SURFACE_EDGE_FADE, 0, 0, -1, COLOR(red, green, blue),
             MODE_GLASS(alpha) | MODE_SECOND_LAYER | MODE_IN_FRONT), {
            POINT(10, -0.1, 0, 127, 0, -127),
            POINT(-10, -0.1, 0, 127, 0, -127),
            POINT(-10, 0.1, 0, 127, 0, -127),
            POINT(10, 0.1, 0, 127, 0, -127),
        }
    };

    shape_beam = quad;
    SEND(address, shape_beam);
    return address;
}

void shape_create_blue_model(s32 *address)
{
    s32 count;

    *address = shape_memory_next;
    count = shape_blue_model_end - shape_blue_model;
    polygons_send(shape_blue_model, *address, count);
    shape_memory_next += count;
}
