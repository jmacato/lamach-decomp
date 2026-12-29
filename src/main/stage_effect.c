#include "translate.h"
#include "camera.h"
#include "vehicle.h"
#include "task.h"
#include "heap.h"
#include "game.h"
#include "layer.h"
#include "effect.h"
#include "draw.h"
#include "ground.h"
#include "render.h"
#include "sound.h"
#include "tiles.h"
#include "view.h"
#include "vector.h"
#include "matrix.h"

#define FRONT_LAYER 1
#define BACK_LAYER 2

#define RADIANS(degrees) ((f32)((degrees) * 3.14159265 / 180.0))
#define BLEND(from, to, t) (((to) - (from)) * (t) + (from))

enum { DROP_FALLING, DROP_SPLASH, DROP_RESTART = 5 };
enum { TRACER_BLUE, TRACER_YELLOW };

typedef struct {
    Polygon polygon;
    Vertex corner[4];
} Quad;

/* The fields of a polygon that select its texture. */
typedef struct {
    s32 pattern, size, column, row;
} Texture;

typedef struct {
    Memory *next;
    f32 view_limit;
    f32 distance;
    s32 model;
    s32 chip_address;
    s32 far;
    s32 (*visible)(void);
} Shape;

typedef struct {
    Job job;
    f32 time;
    f32 step;
    f32 x;
    f32 y;
} Zoom;

typedef struct {
    Job job;
    f32 width;
    f32 height;
    f32 step;
    f32 x;
    f32 y;
} Iris;

typedef struct {
    Job job;
    f32 level;
    f32 step;
    u16 faded_layers;
} Fade;

typedef struct {
    Job job;
    f32 *time;
    s32 period;
    s32 end;
} LightBlink;

typedef struct {
    Job job;
    f32 range;
    f32 level;
    f32 step;
    u16 color;
} LightFlash;

typedef struct {
    Vec position;
    Vec velocity;
    Vec corner[4];
    u16 state;
    u16 frame;
    Texture falling;
    Texture splash;
} Drop;

struct Rain {
    Job job;
    s32 count;
    s32 size;
    Drop *drops;
    Quad *quads;
    Vehicle *ground;
    s32 left, front, right, back;
};

typedef struct {
    Job job;
    s32 count;
    s32 size;
    Drop *drops;
    Quad *quads;
    Vehicle *ground;
    s32 left, front, right, back;
    s32 top;
    Vec position;
    s32 spare;
    s32 spare2;
    s32 (*visible)(void);
} Waterfall;

typedef struct {
    Job job;
    Vec position;
    Vec rotation;
    Vec velocity;
    f32 height;
    s32 model;
    Vehicle *ground;
} Ball;

typedef struct {
    Job job;
    Vec position;
    Vec velocity;
    Angles rotation;
    Angles spin;
    s32 model;
    u32 time;
    u32 life;
    s32 smoke;
} Shard;

struct Scenery {
    Job job;
    f32 view_limit;
    f32 near_distance;
    Vec position;
    Angles rotation;
    s32 model;
    s32 (*visible)(void);
};

typedef struct {
    Job job;
    f32 view_limit;
    Vec position;
    s32 rotation;
    s32 model;
} Post;

typedef struct {
    Job job;
    f32 view_limit;
    Vec position;
    s32 rotation;
    s32 model;
    s32 kind;
} Tree;

typedef struct {
    Job job;
    s32 model;
    f32 view_limit;
    Vec position;
} Billboard;

typedef struct {
    Job job;
    s32 sound;
    s32 time;
} MusicChange;

typedef struct {
    Job job;
    Vec velocity;
    Vec position;
    f32 speed;
    u32 frame;
    s32 kind;
} Tracer;

typedef struct {
    Job job;
    s32 sound;
    s32 interval;
    s32 count;
    s32 time;
    s32 limit;
} SoundRepeat;

extern void sound_fade_out(s32);

const f32 corner_scale = 2048.0f;

static __inline__ s32 own_corners(Polygon *polygon)
{
    u32 flags = polygon->flags;
    s32 corners = (flags & POLYGON_QUAD) ? 4 : 3;

    if (flags & 1)
        corners--;
    if (flags & 2)
        corners--;
    if (flags & 4)
        corners--;
    if (flags & 8)
        corners--;
    return corners;
}

s32 polygons_count(Polygon *polygon)
{
    s32 count = 0;
    Polygon *last;
    s32 corners;

    do {
        last = polygon;
        corners = own_corners(polygon);
        SKIP_POLYGON(polygon, corners);
        count++;
    } while (!(last->surface & SURFACE_LAST));
    return count;
}

s32 polygons_count_corners(Polygon *polygon)
{
    s32 count = 0;
    Polygon *last;
    s32 corners;

    do {
        last = polygon;
        corners = own_corners(polygon);
        SKIP_POLYGON(polygon, corners);
        count += corners;
    } while (!(last->surface & SURFACE_LAST));
    return count;
}

s32 *words_copy_to_heap(const s32 *from, u32 words)
{
    s32 *copy = heap_alloc(words * sizeof(s32));
    s32 *to = copy;
    u32 i;

    for (i = 0; i < words; i++)
        *to++ = *from++;
    return copy;
}

void screen_zoom_update(Zoom *zoom)
{
    if (zoom->time == 1.0f)
        zoom->job.flags = JOB_END;
    zoom->time += zoom->step;
    if (zoom->time > 1.0f)
        zoom->time = 1.0f;
}

void screen_zoom_draw(Zoom *zoom)
{
    camera.left = BLEND(zoom->x, 0.0f, zoom->time);
    camera.top = BLEND(zoom->y, 0.0f, zoom->time);
    camera.right = BLEND(zoom->x, 494.0f, zoom->time);
    camera.bottom = BLEND(zoom->y, 383.0f, zoom->time);
}

void screen_zoom_end(void)
{
    camera.left = 0;
    camera.top = 0;
    camera.right = 494;
    camera.bottom = 383;
}

void screen_zoom_start(f32 x, f32 y, f32 time)
{
    Zoom *zoom = job_create(sizeof(Zoom));

    zoom->job.update = screen_zoom_update;
    zoom->job.draw = screen_zoom_draw;
    zoom->job.end = screen_zoom_end;
    zoom->x = x;
    zoom->y = y;
    zoom->step = FRAME_SECONDS / time;
    zoom->time = -zoom->step;
    camera.left = camera.top = camera.right = camera.bottom = 0;
}

void screen_iris_update(Iris *iris)
{
    if (iris->width < 1.0f) {
        iris->width += iris->step;
        if (iris->width > 1.0f)
            iris->width = 1.0f;
    } else {
        if (iris->height == 1.0f)
            iris->job.flags = JOB_END;
        iris->height += iris->step;
        if (iris->height > 1.0f)
            iris->height = 1.0f;
    }
}

void screen_iris_draw(Iris *iris)
{
    camera.left = BLEND(iris->x, 0.0f, iris->width);
    camera.top = BLEND(iris->y, 0.0f, iris->height);
    camera.right = BLEND(iris->x, 495.0f, iris->width);
    camera.bottom = BLEND(iris->y, 383.0f, iris->height);
}

void screen_iris_end(void)
{
    camera.left = 0;
    camera.top = 0;
    camera.right = 495;
    camera.bottom = 383;
}

void screen_iris_start(f32 x, f32 y, f32 time)
{
    Iris *iris = job_create_last(sizeof(Iris));

    iris->job.update = screen_iris_update;
    iris->job.draw = screen_iris_draw;
    iris->job.end = screen_iris_end;
    iris->x = x;
    iris->y = y;
    iris->width = iris->height = 0.0f;
    iris->step = FRAME_SECONDS / (time / 2.0f);
}

static __inline__ void cover(Fade *fade, s32 color)
{
    if (fade->faded_layers & FRONT_LAYER)
        plane_pair_set_color(1, color, color, color);
    if (fade->faded_layers & BACK_LAYER)
        plane_pair_set_color(4, color, color, color);
}

void fade_to_black_update(Fade *fade)
{
    if (fade->level == 1.0f)
        fade->job.flags = JOB_END;
    fade->level += fade->step;
    if (fade->level > 1.0f)
        fade->level = 1.0f;
}

void fade_to_black_draw(Fade *fade)
{
    s32 color = fade->level * -128.0f;

    cover(fade, color);
}

void fade_to_black_end(Fade *fade)
{
    cover(fade, 0);
}

Job *fade_to_black_start(s32 faded_layers, f32 time)
{
    Fade *fade = job_create(sizeof(Fade));

    fade->job.flags |= JOB_ALWAYS;
    fade->job.update = fade_to_black_update;
    fade->job.draw = fade_to_black_draw;
    fade->job.end = fade_to_black_end;
    fade->level = float_zero;
    fade->step = FRAME_SECONDS / time;
    fade->faded_layers = faded_layers;
    return &fade->job;
}

void fade_from_black_update(Fade *fade)
{
    if (fade->level == 0.0f)
        fade->job.flags = JOB_END;
    fade->level -= fade->step;
    if (fade->level < float_zero)
        fade->level = float_zero;
}

void fade_from_black_draw(Fade *fade)
{
    s32 color = fade->level * -128.0f;

    cover(fade, color);
}

void fade_from_black_end(Fade *fade)
{
    cover(fade, 0);
}

Job *fade_from_black_start(s32 faded_layers, f32 time)
{
    Fade *fade = job_create(sizeof(Fade));

    fade->job.flags |= JOB_ALWAYS;
    fade->job.update = fade_from_black_update;
    fade->job.draw = fade_from_black_draw;
    fade->job.end = fade_from_black_end;
    fade->level = 1.0f;
    fade->step = FRAME_SECONDS / time;
    fade->faded_layers = faded_layers;
    fade_from_black_draw(fade);
    return &fade->job;
}

void fade_from_white_update(Fade *fade)
{
    if (fade->level == 0.0f)
        fade->job.flags = JOB_END;
    fade->level -= fade->step;
    if (fade->level < float_zero)
        fade->level = float_zero;
}

void fade_from_white_draw(Fade *fade)
{
    s32 color = fade->level * 128.0f;

    cover(fade, color);
}

void fade_from_white_end(Fade *fade)
{
    cover(fade, 0);
}

Job *fade_from_white_start(s32 faded_layers, f32 time)
{
    Fade *fade = job_create(sizeof(Fade));

    fade->job.flags |= JOB_ALWAYS;
    fade->job.update = fade_from_white_update;
    fade->job.draw = fade_from_white_draw;
    fade->job.end = fade_from_white_end;
    fade->level = 1.0f;
    fade->step = FRAME_SECONDS / time;
    fade->faded_layers = faded_layers;
    fade_from_white_draw(fade);
    return &fade->job;
}

#define SET_SPOT(color, range) \
    viewport->spot_color = color; \
    viewport->spot_fog_color = color; \
    viewport->spot_width = 4; \
    viewport->spot_height = 5; \
    viewport->spot_x = 248 * 8; \
    viewport->spot_y = 192 * 8; \
    viewport->spot_range = range

void light_blink_update(LightBlink *blink)
{
    if (blink->end <= *blink->time)
        blink->job.flags = JOB_END;
}

f32 light_blink_levels[] = {
    1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 7.0f, 6.0f, 5.0f, 4.0f, 3.0f, 2.0f, 1.0f, 0.0f,
};

void light_blink_draw(LightBlink *blink)
{
    s32 phase = (s32)*blink->time % blink->period;
    Layer *viewport;

    if (phase >= 0 && phase < 16) {
        viewport = layer_get();
        SET_SPOT(SPOT_YELLOW, light_blink_levels[phase] / 8.0f * 150.0f);
    }
}

void light_blink_end(void)
{
    Layer *viewport = layer_get();

    SET_SPOT(SPOT_OFF, 0.0f);
}

void light_blink_start(f32 *time, s32 period, s32 end)
{
    LightBlink *blink = job_create(sizeof(LightBlink));

    blink->job.update = light_blink_update;
    blink->job.draw = light_blink_draw;
    blink->job.end = light_blink_end;
    blink->time = time;
    blink->period = period;
    blink->end = end;
}

void light_flash_update(LightFlash *flash)
{
    flash->level -= flash->step;
    if (flash->level <= 0.0f) {
        flash->level = 0.0f;
        flash->job.flags = JOB_END;
    }
}

void light_flash_draw(LightFlash *flash)
{
    Layer *viewport = layer_get();

    SET_SPOT(flash->color, flash->range * flash->level);
}

void light_flash_end(void)
{
    Layer *viewport = layer_get();

    SET_SPOT(SPOT_OFF, 0.0f);
}

void light_flash_start(f32 range, f32 time, u16 color)
{
    LightFlash *flash = job_create_last(sizeof(LightFlash));

    flash->job.update = light_flash_update;
    flash->job.draw = light_flash_draw;
    flash->job.end = light_flash_end;
    flash->range = range;
    flash->step = FRAME_SECONDS / time;
    flash->level = flash->step + 1.0f;
    flash->color = color;
}

#define TURN_CORNER(i) \
    mat_apply_xyz(quad->corner[i].x, quad->corner[i].y, quad->corner[i].z, &x, &y, &z); \
    drop->corner[i].x = x / 2048.0f; \
    drop->corner[i].y = y / 2048.0f; \
    drop->corner[i].z = z / 2048.0f

#define PLACE(i, axis) \
    quad->corner[i].axis = (drop->position.axis + drop->corner[i].axis) * 2048.0f

#define PLACE_FLAT(i) \
    PLACE(i, x); \
    PLACE(i, z)

#define PLACE_HEIGHT() \
    PLACE(0, y); \
    PLACE(1, y); \
    PLACE(2, y); \
    PLACE(3, y)

#define PLACE_CORNER(i) \
    PLACE(i, x); \
    PLACE(i, y); \
    PLACE(i, z)

#define PLACE_CORNERS() \
    PLACE_CORNER(0); \
    PLACE_CORNER(1); \
    PLACE_CORNER(2); \
    PLACE_CORNER(3)

#define SET_TEXTURE(polygon, texture) \
    polygon.pattern = texture.pattern; \
    polygon.size = texture.size; \
    polygon.column = texture.column; \
    polygon.row = texture.row

#define GET_TEXTURE(texture, polygon) \
    texture.pattern = polygon.pattern; \
    texture.size = polygon.size; \
    texture.column = polygon.column; \
    texture.row = polygon.row

void rain_init(Rain *rain, Quad *falling, Quad *splash, s32 words, u32 count)
{
    u32 i;
    Quad *quad;
    Drop *drop;
    Quad landed;
    f32 x, y, z;
    s32 size;
    u8 surface;

    rom_bank_select(BANK_CULLING);
    rain->count = count;
    size = count * (sizeof(Quad) / 4);
    rain->size = size;
    rain->drops = heap_alloc(count * sizeof(Drop));
    rain->quads = heap_alloc(size * 4);

    drop = rain->drops;
    quad = rain->quads;
    mat_push_unit();
    for (i = 0; i < count; i++, drop++, quad++) {
        if (RADIANS(random_range(-180, 180)) != 0.0f)
            mat_rotate_y_radians(RADIANS(random_range(-180, 180)));

        *quad = *falling;
        landed = *splash;
        surface = quad->polygon.surface | SURFACE_DOUBLE_SIDED;
        surface &= ~SURFACE_LAST;
        quad->polygon.surface = surface;

        drop->position.x = random_range(rain->left, rain->right);
        drop->position.y = random_range(0, 500);
        drop->position.z = random_range(rain->front, rain->back);
        drop->velocity.x = 0.0f;
        drop->velocity.y = random_range(-2, 2) - 10;
        drop->velocity.z = 0.0f;
        drop->state = DROP_FALLING;

        TURN_CORNER(0);
        TURN_CORNER(1);
        TURN_CORNER(2);
        TURN_CORNER(3);
        PLACE_CORNERS();
        GET_TEXTURE(drop->falling, quad->polygon);
        GET_TEXTURE(drop->splash, landed.polygon);
    }
    rain->quads[count - 1].polygon.surface |= SURFACE_LAST;
    mat_pop();
}

void rain_update(Rain *rain)
{
    Vec unused[2];
    Vec hit;
    f32 time;
    s32 count;
    Drop *drop;
    Quad *quad;
    f32 look_x, look_y, look_z;
    f32 x, y, z;
    f32 dx, dy, dz;
    s32 i;

    rom_bank_select(BANK_COLLISION);
    count = rain->count;
    drop = rain->drops;
    quad = rain->quads;
    look_x = camera_direction.x;
    look_y = camera_direction.y;
    look_z = camera_direction.z;
    x = camera.position.x;
    y = camera.position.y;
    z = camera.position.z;

    for (i = 0; i < count; i++, drop++, quad++) {
        switch (drop->state) {
        case DROP_FALLING:
            dx = x - drop->position.x;
            dy = y - drop->position.y;
            dz = z - drop->position.z;
            if (dx * look_x + dy * look_y + dz * look_z < -0.4f &&
                mesh_hit_line(rain->ground->map, rain->ground->mesh, &drop->position, &drop->velocity,
                    &hit, &time)) {
                drop->position.x = hit.x;
                drop->position.y = hit.y;
                drop->position.z = hit.z;
                drop->state++;
            } else if (drop->position.y < -50.0f) {
                drop->position.x = hit.x;
                drop->position.y = hit.y;
                drop->position.z = hit.z;
                drop->state++;
            } else {
                VEC_INC(drop->position, drop->velocity);
            }
            break;

        case DROP_SPLASH:
            PLACE_FLAT(0);
            PLACE_FLAT(1);
            PLACE_FLAT(2);
            PLACE_FLAT(3);
            SET_TEXTURE(quad->polygon, drop->splash);
            drop->state++;
            break;

        case DROP_RESTART:
            drop->position.x = random_range(rain->left, rain->right);
            drop->position.y += random_range(300, 500);
            drop->position.z = random_range(rain->front, rain->back);
            drop->velocity.y = random_range(-2, 2) - 10;
            PLACE_FLAT(0);
            PLACE_FLAT(1);
            PLACE_FLAT(2);
            PLACE_FLAT(3);
            SET_TEXTURE(quad->polygon, drop->falling);
            drop->state = DROP_FALLING;
            break;

        default:
            drop->state++;
            break;
        }
        PLACE_HEIGHT();
    }
}

void rain_draw(Rain *rain)
{
    s32 list = shape_upload(rain->quads, rain->size);

    mat_push();
    mat_translate(0.0f, 0.0f, 0.0f);
    node_draw_model(list, 0, 0);
    mat_pop();
}

void rain_end(Rain *rain)
{
    heap_free(rain->drops);
    heap_free(rain->quads);
}

Rain *rain_create(Quad *falling, Quad *splash, s32 words, u32 count, Vehicle *ground,
    s32 left, s32 front, s32 right, s32 back)
{
    Rain *rain = job_create_last(sizeof(Rain));

    rain->job.update = rain_update;
    rain->job.draw = rain_draw;
    rain->job.end = rain_end;
    rain->left = left;
    rain->front = front;
    rain->right = right;
    rain->back = back;
    rain_init(rain, falling, splash, words, count);
    rain->ground = ground;
    return rain;
}

void ball_update(Ball *ball)
{
    Vec step, hit;
    f32 time;
    const MeshFace *face;
    f32 amount;

    step.x = ball->velocity.x;
    step.y = 0.0f;
    step.z = ball->velocity.z;
    rom_bank_select(BANK_COLLISION);
    face = mesh_hit_line(ball->ground->map, ball->ground->mesh, &ball->position, &step, &hit, &time);
    if (face) {
        amount = VEC_DOT(step, face->normal) * -2.0f;
        VEC_INC_BY(ball->velocity, face->normal, amount);
        amount = 1.0f - time;
        VEC_INC_BY(ball->position, step, amount);
    } else {
        ball->position.x += step.x;
        ball->position.z += step.z;
    }

    step.x = 0.0f;
    step.y = ball->velocity.y;
    step.z = 0.0f;
    if (mesh_hit_line(ball->ground->map, ball->ground->mesh, &ball->position, &step, &hit, &time)) {
        ball->position.x = hit.x;
        ball->position.y = hit.y;
        ball->position.z = hit.z;
        ball->velocity.y = 0.0f;
    } else {
        ball->velocity.y += -1.0f;
    }
    if (ball->position.y < -100.0)
        ball->position.y += 200.0;
}

void ball_draw(Ball *ball)
{
    f32 x = camera.position.x - ball->position.x;
    f32 y = camera.position.y - ball->position.y;
    f32 z = camera.position.z - ball->position.z;

    if (x * camera_direction.x + y * camera_direction.y + z * camera_direction.z < -0.3) {
        mat_push();
        mat_translate(ball->position.x, ball->position.y + ball->height, ball->position.z);
        if (ball->rotation.y != 0.0f)
            mat_rotate_y_radians(ball->rotation.y);
        if (ball->rotation.x != 0.0f)
            mat_rotate_x_radians(ball->rotation.x);
        if (ball->rotation.z != 0.0f)
            mat_rotate_z_radians(ball->rotation.z);
        model_draw(ball->model);
        mat_pop();
    }
}

Ball *ball_create(Vehicle *ground, Vec *position, Vec *rotation, f32 height, s32 model, f32 speed)
{
    Ball *ball = job_create_last(sizeof(Ball));
    s32 angle;

    ball->job.update = ball_update;
    ball->job.draw = ball_draw;
    ball->model = model;
    ball->ground = ground;
    ball->position = *position;
    ball->rotation = *rotation;
    ball->height = height;
    mat_push_unit();
    angle = random_range(-180, 180) * 32768.0 / 180.0;
    if (angle)
        mat_rotate_y(angle);
    mat_apply_xyz(0.0f, 0.0f, speed, &ball->velocity.x, &ball->velocity.y, &ball->velocity.z);
    mat_pop();
    return ball;
}

const Vec shard_offsets[] = {
    { 0.0f, 0.0f, 0.0f },
    { 10.0f, 10.0f, 10.0f },
    { -10.0f, -10.0f, -10.0f },
    { 10.0f, -10.0f, 10.0f },
    { -10.0f, -10.0f, 10.0f },
    { 10.0f, -10.0f, -10.0f },
    { -10.0f, -10.0f, 10.0f },
    { 10.0f, -10.0f, -10.0f }
};

void shard_update(Shard *shard)
{
    Vec unused;
    Vec normal;
    f32 time;
    Vehicle *solid;
    f32 amount;

    if (ground_hit_line(&shard->position, &shard->velocity, &time, &normal, &solid, FACES_FOR_SHOTS)) {
        amount = VEC_DOT(shard->velocity, normal) * -2.0f;
        VEC_INC_BY(shard->velocity, normal, amount);
        amount = 1.0f - time;
        shard->position.x = shard->position.x + shard->velocity.x * time + amount * shard->velocity.x;
        shard->position.y = shard->position.y + shard->velocity.y * time + amount * shard->velocity.y;
        shard->position.z = shard->position.z + shard->velocity.z * time + amount * shard->velocity.z;
    } else {
        VEC_INC(shard->position, shard->velocity);
    }
    VEC_INC(shard->rotation, shard->spin);
    shard->velocity.y += VEHICLE_GRAVITY * FRAME_SECONDS * FRAME_SECONDS;
    VEC_SCALE(shard->velocity, 0.98f);

    if (shard->smoke & 1) {
        s32 phase = shard->time & 7;

        if (phase == 0)
            flipbook_create(&shard->position, &vec_zero, &vec_zero, FLIPBOOK_EXPLOSION,
                ((s32)shard->velocity.y & 3) + 2.0);
        else if (phase == 5)
            flipbook_create(&shard->position, &vec_zero, &vec_zero, FLIPBOOK_EXPLOSION_FIRE,
                ((s32)shard->velocity.y & 3) + 3.0);
    }
    if (shard->time >= shard->life)
        shard->job.flags = JOB_END;
    shard->time++;
}

void shard_draw(Shard *shard)
{
    mat_push();
    TRANSLATE(shard->position);
    ROTATE_ZYX(shard->rotation);
    model_draw(shard->model);
    mat_pop();
}

void shard_create(Vec *position, Angles *rotation, Vec *velocity, Angles *spin,
    s32 model, u16 life, u16 smoke)
{
    Shard *shard = job_create_last(sizeof(Shard));

    shard->job.update = shard_update;
    shard->job.draw = shard_draw;
    shard->position.x = position->x;
    shard->position.y = position->y;
    shard->position.z = position->z;
    shard->velocity.x = velocity->x;
    shard->velocity.y = velocity->y;
    shard->velocity.z = velocity->z;
    shard->rotation.x = rotation->x;
    shard->rotation.y = rotation->y;
    shard->rotation.z = rotation->z;
    shard->spin.x = spin->x;
    shard->spin.y = spin->y;
    shard->spin.z = spin->z;
    shard->model = model;
    shard->time = 0;
    shard->life = life;
    shard->smoke = smoke;
}

void waterfall_init(Waterfall *fall, Quad *falling, Quad *splash, s32 words, u32 count)
{
    u32 i;
    Quad *quad;
    Drop *drop;
    Quad landed;
    f32 x, y, z;
    f32 scale;
    s32 size;
    u8 surface;

    rom_bank_select(BANK_CULLING);
    fall->count = count;
    size = count * (sizeof(Quad) / 4);
    fall->size = size;
    fall->drops = heap_alloc(count * sizeof(Drop));
    fall->quads = heap_alloc(size * 4);

    drop = fall->drops;
    quad = fall->quads;
    mat_push_unit();
    for (i = 0; i < count; i++, drop++, quad++) {
        mat_unit();
        if (RADIANS(random_range(-30, 30)) != 0.0f)
            mat_rotate_y_radians(RADIANS(random_range(-30, 30)));
        scale = random_range(200, 600) / 100.0f;
        mat_scale(scale, random_range(200, 700) / 100.0f, 0.0f);

        *quad = *falling;
        landed = *splash;
        surface = quad->polygon.surface | SURFACE_DOUBLE_SIDED;
        surface &= ~SURFACE_LAST;
        quad->polygon.surface = surface;

        drop->position.x = random_range(fall->left, fall->right);
        drop->position.y = random_range(0, fall->top);
        drop->position.z = random_range(fall->front, fall->back);
        drop->velocity.x = (random_range(1, 100) - 50) / 100.0f;
        drop->velocity.y = -(f32)random_range(1, 100) / 500.0f;
        drop->velocity.z = -(f32)random_range(1, 350) / 600.0f;
        drop->state = DROP_FALLING;
        drop->frame = random_range(1, 10);

        TURN_CORNER(0);
        TURN_CORNER(1);
        TURN_CORNER(2);
        TURN_CORNER(3);
        PLACE_CORNERS();
        GET_TEXTURE(drop->falling, quad->polygon);
        GET_TEXTURE(drop->splash, landed.polygon);
    }
    fall->quads[count - 1].polygon.surface |= SURFACE_LAST;
    mat_pop();
}

void waterfall_update(Waterfall *fall)
{
    Vec unused;
    Vec position;
    Vec hit;
    s32 count;
    Drop *drop;
    Quad *quad;
    s32 i;

    if (fall->visible && !fall->visible())
        return;
    position.x = fall->position.x;
    position.y = fall->position.y;
    position.z = fall->position.z;
    if (view_has_point(&position, -0.8f)) {
        count = fall->count;
        drop = fall->drops;
        quad = fall->quads;
        for (i = 0; i < count; i++, drop++, quad++) {
            switch (drop->state) {
            case DROP_FALLING:
                if (drop->position.y < 0.0f) {
                    drop->position.x = hit.x;
                    drop->position.y = hit.y;
                    drop->position.z = hit.z;
                    drop->state++;
                } else {
                    VEC_INC(drop->position, drop->velocity);
                }
                drop->velocity.y += (f32)VEHICLE_GRAVITY * FRAME_SECONDS * FRAME_SECONDS * 1.1f;
                break;

            case DROP_SPLASH:
                PLACE_CORNERS();
                SET_TEXTURE(quad->polygon, drop->splash);
                drop->state++;
                break;

            case DROP_RESTART:
                drop->position.x = random_range(fall->left, fall->right);
                drop->position.y += fall->top;
                drop->position.z = random_range(fall->front, fall->back);
                drop->velocity.y = -(f32)random_range(1, 100) / 500.0f;
                drop->frame = random_range(1, 10);
                PLACE_CORNERS();
                SET_TEXTURE(quad->polygon, drop->falling);
                drop->state = DROP_FALLING;
                break;

            default:
                drop->state++;
                break;
            }
            PLACE_CORNERS();
            quad->polygon.mode = (quad->polygon.mode & ~MODE_ALPHA) | drop->frame >> 1 << 18;
            if (++drop->frame > 61)
                drop->frame = 62;
        }
    }
}

void waterfall_draw(Waterfall *fall)
{
    Vec position;
    s32 list;

    if (fall->visible && !fall->visible())
        return;
    position.x = fall->position.x;
    position.y = fall->position.y;
    position.z = fall->position.z;
    if (view_has_point(&position, -0.8f)) {
        list = shape_upload(fall->quads, fall->size);
        mat_push();
        TRANSLATE(fall->position);
        node_draw_model(list, 0, 0);
        mat_pop();
    }
}

void waterfall_end(Waterfall *fall)
{
    heap_free(fall->drops);
    heap_free(fall->quads);
}

Waterfall *waterfall_create(Quad *falling, Quad *splash, s32 words, u32 count, f32 x, f32 y, f32 z,
    s32 left, s32 front, s32 right, s32 back, s32 top, s32 spare, s32 spare2, s32 (*visible)(void))
{
    Waterfall *fall = job_create_last(sizeof(Waterfall));

    fall->job.update = waterfall_update;
    fall->job.draw = waterfall_draw;
    fall->job.end = waterfall_end;
    fall->left = left;
    fall->front = front;
    fall->right = right;
    fall->back = back;
    fall->top = top;
    fall->position.x = x;
    fall->position.y = y;
    fall->position.z = z;
    waterfall_init(fall, falling, splash, words, count);
    fall->spare = spare;
    fall->spare2 = spare2;
    fall->visible = visible;
    return fall;
}

void scenery_draw(Scenery *scenery)
{
    f32 distance;

    if (scenery->visible && !scenery->visible())
        return;
    distance = vec_distance_squared(&scenery->position, &camera.position);
    if (view_has_point(&scenery->position, scenery->view_limit) || distance < scenery->near_distance) {
        mat_push();
        TRANSLATE(scenery->position);
        ROTATE_ZYX(scenery->rotation);
        model_draw(scenery->model);
        mat_pop();
    }
}

Scenery *scenery_create(s32 model, const Vec *position, const Angles *rotation, f32 view_limit,
    s32 (*visible)(void))
{
    Scenery *scenery = job_create_last(sizeof(Scenery));

    scenery->job.draw = scenery_draw;
    scenery->view_limit = view_limit;
    scenery->near_distance = 0.0f;
    scenery->model = model;
    scenery->position = *position;
    scenery->rotation.x = rotation->x;
    scenery->rotation.y = rotation->y;
    scenery->rotation.z = rotation->z;
    scenery->visible = visible;
    return scenery;
}

void scenery_set_near(Scenery *scenery, f32 distance)
{
    scenery->near_distance = distance * distance;
}

void scenery_vehicle_draw(Vehicle *scenery)
{
    Shape *shape = scenery->task.memory;

    if (shape) {
        if (shape->visible && !shape->visible())
            return;
        mat_push();
        TRANSLATE(scenery->position);
        ROTATE_ZYX(scenery->rotation);
        if (shape->model) {
            if (shape->far && !(vec_distance_squared(&camera.position, &scenery->position) < shape->distance))
                model_draw(shape->far);
            else
                model_draw(shape->model);
        } else {
            if (shape->far && !(vec_distance_squared(&camera.position, &scenery->position) < shape->distance))
                model_draw_address(shape->far);
            else
                model_draw_address(shape->chip_address);
        }
        mat_pop();
    }
}

Vehicle *scenery_vehicle_start(Vehicle *scenery)
{
    Shape *shape = heap_alloc(sizeof(Shape));

    shape->next = 0;
    scenery->task.memory = shape;
    return scenery;
}

void scenery_vehicle_stop(Vehicle *scenery)
{
}

Vehicle *scenery_vehicle_setup(Vehicle *scenery, Vehicle *parent, s32 model, s32 chip_address,
    f32 view_limit, s32 (*visible)(void))
{
    Shape *shape;

    scenery->parent = (Actor *)parent;
    shape = scenery->task.memory;
    if (shape) {
        shape->view_limit = view_limit;
        shape->model = model;
        shape->chip_address = chip_address;
        shape->far = 0;
        shape->distance = 10000.0f * 10000.0f;
        shape->visible = visible;
    }
    return scenery;
}

void scenery_vehicle_set_far(Vehicle *scenery, s32 far, f32 distance)
{
    Shape *shape = scenery->task.memory;

    if (shape) {
        shape->far = far;
        shape->distance = distance * distance;
    }
}

void post_draw(Post *post)
{
    f32 x = camera.position.x - post->position.x;
    f32 z = camera.position.z - post->position.z;

    if (x * x + z * z < 1300.0 * 1300.0 && view_has_point(&post->position, post->view_limit)) {
        mat_push();
        TRANSLATE(post->position);
        if (post->rotation)
            mat_rotate_y(post->rotation);
        model_draw(post->model);
        mat_pop();
    }
}

void post_create(s32 model, Vec *position, Angles *rotation, f32 view_limit)
{
    Post *post = job_create_last(sizeof(Post));

    post->job.draw = post_draw;
    post->view_limit = view_limit;
    post->model = model;
    post->position = *position;
    post->rotation = rotation->y;
}

void music_change_update(MusicChange *change)
{
    if (--change->time < 0)
        change->job.flags = JOB_END;
}

void music_change_end(MusicChange *change)
{
    sound_play_music(change->sound);
}

Job *music_change_start(s32 sound, s32 fade, s32 time)
{
    MusicChange *change = job_create_last(sizeof(MusicChange));

    change->job.update = music_change_update;
    change->job.end = music_change_end;
    change->time = fade + time;
    change->sound = sound;
    sound_fade_out(fade);
    return &change->job;
}

void billboard_draw(Billboard *board)
{
    Matrix *matrix;

    if (view_has_point(&board->position, board->view_limit)) {
        mat_push_empty();
        mat_load(&camera.pose);
        matrix = mat_current();
        matrix->pos.x = board->position.x;
        matrix->pos.y = board->position.y;
        matrix->pos.z = board->position.z;
        model_draw(board->model);
        mat_pop();
    }
}

void billboard_create(s32 model, const Vec *position, f32 view_limit)
{
    Billboard *board = job_create_last(sizeof(Billboard));

    board->job.draw = billboard_draw;
    board->model = model;
    board->view_limit = view_limit;
    board->position = *position;
}

void tree_draw(Tree *tree)
{
    f32 x, z;

    if (view_has_point(&tree->position, tree->view_limit)) {
        x = camera.position.x - tree->position.x;
        z = camera.position.z - tree->position.z;
        if (x * x + z * z < 2000.0 * 2000.0) {
            mat_push();
            TRANSLATE(tree->position);
            if (tree->rotation)
                mat_rotate_y(tree->rotation);
            model_draw(tree->model);
            mat_pop();
        }
    }
}

void tree_create(s32 model, s32 kind, Vec *position, Angles *rotation, f32 view_limit)
{
    Tree *tree = job_create_last(sizeof(Tree));

    tree->job.draw = tree_draw;
    tree->view_limit = view_limit;
    tree->model = model;
    tree->kind = kind;
    tree->position = *position;
    tree->rotation = rotation->y;
}

void tracer_update(Tracer *tracer)
{
    VEC_INC_BY(tracer->position, tracer->velocity, tracer->speed);
    tracer->velocity.y += -0.05f / tracer->speed;
    if (tracer->frame++ > 120)
        tracer->job.flags = JOB_END;
}

static const s32 blue_tracer_models[10] = { 2076, 2078, 2079, 2080, 2081, 2082, 2083, 2084, 2085, 2077 };
static const s32 yellow_tracer_models[10] = { 2086, 2088, 2089, 2090, 2091, 2092, 2093, 2094, 2095, 2087 };

static __inline__ s32 tracer_model(const s32 *models, u32 frame)
{
    return *(frame < 10 ? &models[frame] : &models[9]);
}

void tracer_draw(Tracer *tracer)
{
    if (view_has_point(&tracer->position, 0.8f)) {
        mat_push();
        TRANSLATE(tracer->position);
        mat_face(tracer->velocity.x, tracer->velocity.y, tracer->velocity.z);
        if (tracer->kind == TRACER_BLUE)
            model_draw(tracer_model(blue_tracer_models, tracer->frame));
        else
            model_draw(tracer_model(yellow_tracer_models, tracer->frame));
        mat_pop();
    }
}

void tracer_create(Vec *position, Vec *velocity)
{
    Tracer *tracer = job_create_last(sizeof(Tracer));

    tracer->job.update = tracer_update;
    tracer->job.draw = tracer_draw;
    tracer->position = *position;
    tracer->velocity = *velocity;
    tracer->frame = 0;
    tracer->speed = 25.0f;
    tracer->kind = TRACER_YELLOW;
}

void sound_repeat_update(SoundRepeat *repeat)
{
    if (--repeat->time <= 0) {
        sound_play(repeat->sound);
        repeat->time = repeat->interval;
        if (++repeat->count >= repeat->limit)
            repeat->job.flags = JOB_END;
    }
}

void sound_repeat_start(s32 sound, s32 interval, s32 limit)
{
    SoundRepeat *repeat = job_create_last(sizeof(SoundRepeat));

    repeat->job.update = sound_repeat_update;
    repeat->sound = sound;
    repeat->count = 0;
    repeat->time = 1;
    repeat->interval = interval;
    repeat->limit = limit;
}
