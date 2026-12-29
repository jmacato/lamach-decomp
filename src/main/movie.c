#include "translate.h"
#include "camera.h"
#include "light.h"
#include "pad.h"
#include "player.h"
#include "game.h"
#include "movie.h"
#include "path.h"
#include "image.h"
#include "ai.h"
#include "draw.h"
#include "effect.h"
#include "render.h"
#include "shot.h"
#include "sound.h"
#include "text.h"
#include "tiles.h"
#include "rom/collision.h"
#include "rom/culling.h"
#include "rom/movie.h"
#include "rom/other.h"
#include "rom/scroll.h"
#include "matrix.h"

typedef void (*Run)(void);
extern u32 movie_flag_mesh_size;
extern u32 movie_flag_mesh_address;
extern Vec movie_marker_position;
extern s32 movie_frame;
extern u32 movie_cut_frame;
extern Run *movie_cut;
extern Run movie_saved_stage_run;
extern f32 movie_motion_time;
extern s32 movie_paused;
extern s32 movie_saved_play_enabled;
extern s32 movie_game_flags;
extern Vec movie_light_direction;
extern f32 movie_light_strength;
extern f32 movie_light_ambient;
extern s32 movie_last_active_players;
extern u16 movie_title_image;
extern u16 movie_frame_image;

#define SCREEN_WIDTH 496
#define SCREEN_HEIGHT 384
#define WINDOW_TOP 52
#define WINDOW_BOTTOM 332

#define FLAG_FRAMES 31
#define FLAG_HOLD 4
#define FLAG_MESH_SIZE 845

#define KEY_START1 0x10
#define KEY_START2 0x20

enum {
    CUT_LA_START1 = 0, CUT_LA_START2, CUT_LA_MIDDLE, CUT_LA_BOSS,
    CUT_VEGAS_START1 = 10, CUT_VEGAS_START2,
    CUT_ALCATRAZ_START1 = 20, CUT_ALCATRAZ_START2, CUT_ALCATRAZ_MIDDLE,
    CUT_YOSEMITE_START = 30,
    CUT_VALLEY_START1 = 40, CUT_VALLEY_START2,
    CUT_OPENING_INTRO1 = 100, CUT_OPENING_INTRO2,
    CUT_OPENING_LA1 = 110, CUT_OPENING_LA2, CUT_OPENING_LA3, CUT_OPENING_LA4, CUT_OPENING_LA5,
    CUT_OPENING_DESERT1 = 120, CUT_OPENING_DESERT2, CUT_OPENING_DESERT3, CUT_OPENING_DESERT4,
    CUT_ENDING1 = 130, CUT_ENDING2, CUT_ENDING3, CUT_ENDING4, CUT_ENDING5, CUT_ENDING6
};

#define LIGHT_ALCATRAZ_MOVIE 9

enum { MODEL_MARKER = 191, MODEL_FLAG_POLES = 3508, MODEL_TURNED = 4460 };

enum { MESH_OPENING_SCENE = 0x61112, MESH_ENDING_SCENE = 0x62AD2, MESH_YOSEMITE_SCENE = 0x6378A };

#define READ_ANGLE(angle, still) \
    if (flags & still) { \
        angle = *turns; \
        turns += 2; \
    } else { \
        angle = turns[frame]; \
        turns += stride; \
    }

#define READ_VALUE(value, still) \
    if (flags & still) { \
        value = *values++; \
    } else { \
        value = values[frame]; \
        values += frames; \
    }

#define MOVE_CAMERA(path) \
    rom_bank_select(BANK_CULLING); \
    path_read_view(path, movie_motion_time, 1.0f, &eye, &target, &roll, &fov); \
    camera.position = eye; \
    target.x -= eye.x; \
    target.y -= eye.y; \
    target.z -= eye.z; \
    movie_direction_to_angles(&target, &camera.rotation); \
    camera.rotation.z = roll;

#define PLACE(position, rotation) \
    mat_push_unit(); \
    translate(position); \
    mat_rotate_z(rotation->z); \
    mat_rotate_y(rotation->y); \
    mat_rotate_x(rotation->x);

#define JET(x_offset) \
    mat_push(); \
    mat_translate(x_offset, -8.3121f, -26.6364f); \
    mat_rotate_x(6062); \
    mat_scale(scale.x, scale.y, scale.z); \
    model_draw(model); \
    mat_pop();

#define DRAW_JETS \
    PLACE(position, rotation) \
    JET(7.516f) \
    JET(-7.516f) \
    mat_pop();

#define ENGINE(angle, scale, model) \
    mat_push(); \
    mat_translate(0.0f, 0.37f, -12.56f); \
    mat_rotate_x(-0x4000); \
    mat_rotate_x(angle); \
    mat_scale(scale.x, scale.y, scale.z); \
    model_draw(model); \
    mat_pop();

#define BEGIN_FLAME(x_offset, angle) \
    mat_push(); \
    mat_translate(x_offset, -1.289f, -3.359f); \
    mat_rotate_z(angle);

#define END_FLAME \
    model_draw(model); \
    mat_pop();

#define NOT_NEGATIVE(value) \
    if (value < 0.0) \
        value = 0.0f;

#define CREATE_EFFECT(place, kind, scale) \
    flipbook_create(place, &vec_zero, &vec_zero, kind, scale)

#define DRAW_ENGINES \
    NOT_NEGATIVE(inner.x) \
    NOT_NEGATIVE(inner.y) \
    NOT_NEGATIVE(inner.z) \
    if (outer.x < 0.0) { \
        outer.x = 0.0f; \
        outer.y = 0.0f; \
        outer.z = 0.0f; \
    } \
    PLACE(position, rotation) \
    ENGINE(2273, inner, inner_mesh) \
    ENGINE(2273, outer, outer_mesh) \
    mat_pop(); \
    place = *position; \
    place.y -= 30.0; \
    if (time > 310.0 && time < 415.0) { \
        if ((s32)time % random_range(10, 30) == 0) \
            CREATE_EFFECT(&place, FLIPBOOK_WATER_MIST, 2.0f); \
    }

#define LOAD_FLAG_FRAME(mesh) \
    polygons_send(mesh, address, movie_flag_mesh_size); \
    address += movie_flag_mesh_size;

#define SET_LIGHT(from, new_fade, new_level) \
    light.direction = from; \
    light.strength = new_fade; \
    light.ambient = new_level;

#define SET_WINDOW(x1, y1, x2, y2) \
    camera.left = x1; \
    camera.top = y1; \
    camera.right = x2; \
    camera.bottom = y2;

#define SHOW_TITLE(time, row, height, fade_in, fade_out) \
    if (movie_cut_frame < time - 1) \
        image_draw(64, 0, movie_frame_image); \
    if (movie_cut_frame < time - 1) \
        image_draw_part(0, 20, 0, row, SCREEN_WIDTH, height, movie_title_image); \
    fade = 0; \
    if (movie_cut_frame == 0) \
        fade = -128; \
    if (movie_cut_frame > 0 && movie_cut_frame < fade_in) \
        fade = (movie_cut_frame - fade_in) * 2; \
    if (movie_cut_frame > fade_out) \
        fade = (fade_out - movie_cut_frame) * 2; \
    if (fade < -128) \
        fade = -128; \
    plane_pair_set_color(4, fade, fade, fade); \
    SET_WINDOW(0, 0, 0, 0) \
    if (movie_cut_frame >= time) { \
        SET_WINDOW(0, WINDOW_TOP, SCREEN_WIDTH, WINDOW_BOTTOM) \
        plane_pair_set_color(4, 0, 0, 0); \
    } \
    movie_next_cut_after(time);

#define PLAYS(player) \
    ((players[player].flags & (PLAYER_PLAYING | PLAYER_OUT)) == PLAYER_PLAYING)

#define DRAW_FLAG(frame) \
    node_draw_model(movie_flag_mesh_address + (frame) % FLAG_FRAMES * movie_flag_mesh_size, \
        flag_polygons[(frame) % (FLAG_FRAMES * FLAG_HOLD) / FLAG_HOLD], 0)

const s32 movie_la_start1_models[] = {
    2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246, 2274, 2273, 2264, 2267,
    2234, 4333, 4335, 4336, 4326, 4328, 4329, 4323, 4334, 4321, 4331, 4332, 4327, 4324, 4325, 4330,
    4322, 4320, 4333, 4335, 4336, 4326, 4328, 4329, 4323, 4334, 4321, 4331, 4332, 4327, 4324, 4325,
    4330, 4322, 4320,
};
const s32 movie_la_start2_models[] = {
    4514, 4526, 4527, 4491, 4503, 4504, 4488, 4511, 4487, 4515, 4486, 4512, 4513, 4492, 4489, 4490,
    4485, 4480, 4482, 4483, 4473, 4475, 4476, 4470, 4477, 4484, 4481, 4469, 4478, 4479, 4474, 4471,
    4472, 4468, 6010, 6012, 6013, 6009, 6011, 6325, 6327, 6328, 6324, 6326,
};
const s32 movie_la_middle_models[] = {
    4514, 4526, 4527, 4491, 4503, 4504, 4488, 4511, 4487, 4515, 4486, 4512, 4513, 4492, 4489, 4490,
    4485, 4480, 4482, 4483, 4473, 4475, 4476, 4470, 4477, 4484, 4481, 4469, 4478, 4479, 4474, 4471,
    4472, 4468, 6010, 6012, 6013, 6009, 6011, 6325, 6327, 6328, 6324, 6326, 4333, 4335, 4336, 4326,
    4328, 4329, 4323, 4334, 4321, 4331, 4332, 4327, 4324, 4325, 4330, 4322, 4320,
};
const s32 movie_la_boss_models[] = {
    4403, 4405, 4411, 4397, 4399, 4410, 4394, 4404, 4401, 4402, 4398, 4395, 4396, 4400, 4393, 4392,
    2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246, 2274, 2273, 2264, 2267,
    2234, 2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246, 2274, 2273, 2264,
    2267, 2234, 2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246, 2274, 2273,
    2264, 2267, 2234, 2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246, 2274,
    2273, 2264, 2267, 2234, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 2319, 2345, 2343, 2339, 2331,
    2329, 2325, 2315, 2333, 2317, 2337, 2335, 2341, 5940, 2323, 2321, 2327,
};
const s32 movie_la_start1_shadows[] = {
    2841, 2843, 2844, 2834, 2836, 2837, 2831, 2838, 2830, 2835, 2832, 2833, 2842, 2842, 2839, 2840,
    2829, 2841, 2843, 2844, 2834, 2836, 2837, 2831, 2842, 2842, 2839, 2840, 2835, 2832, 2833, 2838,
    2830, 2829, 2841, 2843, 2844, 2834, 2836, 2837, 2831, 2842, 2842, 2839, 2840, 2835, 2832, 2833,
    2838, 2830, 2829,
};
const s32 movie_la_start2_shadows[] = {
    2841, 2843, 2844, 2834, 2836, 2837, 2831, 2838, 2830, 2842, 2842, 2839, 2840, 2835, 2832, 2833,
    2829, 2841, 2843, 2844, 2834, 2836, 2837, 2831, 2838, 2830, 2842, 2842, 2839, 2840, 2835, 2832,
    2833, 2829, 6369, 6528, 6528, 6528, 6528, 6369, 6528, 6528, 6528, 6528,
};
const s32 movie_la_middle_shadows[] = {
    2841, 2843, 2844, 2834, 2836, 2837, 2831, 2838, 2830, 2842, 2842, 2839, 2840, 2835, 2832, 2833,
    2829, 2841, 2843, 2844, 2834, 2836, 2837, 2831, 2838, 2830, 2842, 2842, 2839, 2840, 2835, 2832,
    2833, 2829, 6369, 6528, 6528, 6528, 6528, 6369, 6528, 6528, 6528, 6528, 2841, 2843, 2844, 2834,
    2836, 2837, 2831, 2842, 2842, 2839, 2840, 2835, 2832, 2833, 2838, 2830, 2829,
};
const s32 movie_la_boss_shadows[] = {
    2841, 2843, 2844, 2834, 2836, 2837, 2831, 2842, 2839, 2840, 2835, 2832, 2833, 2838, 2830, 2829,
    2841, 2843, 2844, 2834, 2836, 2837, 2831, 2838, 2830, 2835, 2832, 2833, 2842, 2842, 2839, 2840,
    2829, 2841, 2843, 2844, 2834, 2836, 2837, 2831, 2838, 2830, 2835, 2832, 2833, 2842, 2842, 2839,
    2840, 2829, 2841, 2843, 2844, 2834, 2836, 2837, 2831, 2838, 2830, 2835, 2832, 2833, 2842, 2842,
    2839, 2840, 2829, 2841, 2843, 2844, 2834, 2836, 2837, 2831, 2838, 2830, 2835, 2832, 2833, 2842,
    2842, 2839, 2840, 2829, 0, 0, 0, 0, 0, 0, 0, 2831, 2844, 2843, 2841, 2837, 2836, 2834, 2829,
    2838, 2830, 2840, 2839, 2842, 5940, 2833, 2832, 2835,
};
const s32 movie_vegas_start1_models[] = {
    1186, 1186, 1186, 1186, 1186, 1186, 5173, 5181, 5179, 5185, 5191, 5175, 5195, 5193, 5199, 5177,
    5203, 5201, 5197, 5189, 5187, 5183, 5258, 5263, 5265, 5243, 5246, 5248, 5239, 5250, 5237, 5260,
    5252, 5255, 5245, 5241, 5242, 5235, 4869, 4873, 4875, 4853, 4857, 4859, 4849, 4866, 4847, 4871,
    4867, 4868, 4855, 4851, 4852, 4846, 4869, 4873, 4875, 4853, 4857, 4859, 4849, 4866, 4847, 4871,
    4867, 4868, 4855, 4851, 4852, 4846, 3510, 3518, 3516, 3522, 3528, 3512, 3532, 3530, 3536, 3514,
    3540, 3538, 3534, 3526, 3524, 3520, 3731, 3735, 3737, 3717, 3721, 3723, 3711, 3725, 3709, 3733,
    3727, 3729, 3719, 3713, 3715, 3707, 2382, 5116, 5115, 5113, 5114, 5112, 5117, 2319, 2345, 2343,
    2339, 2331, 2329, 2325, 2315, 2333, 2317, 2337, 2335, 2341, 5940, 2323, 2321, 2327, 2270, 2277,
    2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246, 2274, 2264, 2267, 2234, 2270, 2277,
    2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246, 2274, 2264, 2267, 2234, 1186,
};
const s32 movie_vegas_start2_models[] = {
    4514, 4526, 4527, 4491, 4503, 4504, 4488, 4511, 4487, 4515, 4486, 4512, 4513, 4492, 4489, 4490,
    4485, 4480, 4482, 4483, 4473, 4475, 4476, 4470, 4477, 4484, 4481, 4469, 4478, 4479, 4474, 4471,
    4472, 4468, 6010, 6012, 6013, 6009, 6011, 6325, 6327, 6328, 6324, 6326,
};
const s32 movie_alcatraz_start1_models[] = {
    5151, 5153, 5154, 5144, 5146, 5147, 5141, 5148, 5140, 5152, 5172, 5149, 5150, 5145, 5142, 5143,
    5139, 5151, 5153, 5154, 5144, 5146, 5147, 5141, 5148, 5140, 5152, 5172, 5149, 5150, 5145, 5142,
    5143, 5139, 5151, 5153, 5154, 5144, 5146, 5147, 5141, 5148, 5140, 5152, 5172, 5149, 5150, 5145,
    5142, 5143, 5139, 5151, 5153, 5154, 5144, 5146, 5147, 5141, 5148, 5140, 5152, 5172, 5149, 5150,
    5145, 5142, 5143, 5139, 5151, 5153, 5154, 5144, 5146, 5147, 5141, 5148, 5140, 5152, 5172, 5149,
    5150, 5145, 5142, 5143, 5139, 5151, 5153, 5154, 5144, 5146, 5147, 5141, 5148, 5140, 5152, 5172,
    5149, 5150, 5145, 5142, 5143, 5139,
};
const s32 movie_alcatraz_start2_models[] = {
    4514, 4526, 4527, 4491, 4503, 4504, 4488, 4511, 4487, 4515, 4486, 4512, 4513, 4492, 4489, 4490,
    4485, 4480, 4482, 4483, 4473, 4475, 4476, 4470, 4477, 4484, 4481, 4469, 4478, 4479, 4474, 4471,
    4472, 4468, 6010, 6012, 6013, 6009, 6011, 6325, 6327, 6328, 6324, 6326,
};
const s32 movie_alcatraz_middle_models[] = {
    5905, 2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246, 2274, 2273, 2264,
    2267, 2234, 2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2273, 2243, 2246, 2274,
    2264, 2267, 2234, 320, 322, 323, 313, 315, 316, 310, 321, 318, 319, 317, 309, 314, 311, 312,
    308,
};
const s32 movie_alcatraz_middle_shadows[] = {
    6528, 2841, 2843, 2844, 2834, 2836, 2837, 2831, 2838, 2830, 2835, 2832, 2833, 2842, 6528, 2839,
    2840, 2829, 2841, 2843, 2844, 2834, 2836, 2837, 2831, 2838, 2830, 2835, 6528, 2832, 2833, 2842,
    2839, 2840, 2829, 2841, 2843, 2844, 2834, 2836, 2837, 2831, 2842, 2839, 2840, 2838, 2830, 2835,
    2832, 2833, 2829,
};
const s32 movie_yosemite_start_models[] = {
    6341, 6339, 6340, 6339, 6340, 6338, 6337, 6336, 6336, 6336, 6336, 6336, 6336, 6010, 6012, 6013,
    6009, 6011, 6325, 6327, 6328, 6324, 6326, 4480, 4482, 4483, 4473, 4475, 4476, 4470, 4477, 4484,
    4481, 4469, 4478, 4479, 4474, 4471, 4472, 4468, 4514, 4526, 4527, 4491, 4503, 4504, 4488, 4511,
    4487, 4515, 4486, 4512, 4513, 4492, 4489, 4490, 4485,
};
const s32 movie_yosemite_start_shadows[] = {
    6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6369, 6528, 6528,
    6528, 6528, 6369, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528,
    6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528,
    6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528,
};
const s32 movie_valley_start1_models[] = {
    2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246, 2274, 2264, 2267, 2234,
    2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246, 2274, 2264, 2267, 2234,
    972, 984, 985, 949, 961, 962, 946, 974, 978, 979, 980, 981, 982, 983, 986, 987, 988, 975, 976,
    977, 989, 990, 991, 970, 971, 969, 945, 951, 955, 956, 957, 958, 959, 960, 963, 964, 965, 952,
    953, 954, 966, 967, 968, 947, 948, 944,
};
const s32 movie_valley_start2_models[] = {
    6010, 6012, 6013, 6009, 6011, 6325, 6327, 6328, 6324, 6326, 4480, 4482, 4483, 4473, 4475, 4476,
    4470, 4477, 4484, 4481, 4469, 4478, 4479, 4474, 4471, 4472, 4468, 4514, 4526, 4527, 4491, 4503,
    4504, 4488, 4511, 4487, 4515, 4486, 4512, 4513, 4492, 4489, 4490, 4485, 2754, 2754, 2754, 2754,
    2754,
};
const s32 movie_opening_intro1_models[] = {
    2461, 2466, 2468, 2443, 2448, 2450, 2437, 2522, 2526, 2527, 2528, 2529, 2530, 2531, 2536, 2537,
    2538, 2523, 2524, 2525, 2539, 2540, 2541, 2457, 2459, 2488, 2492, 2493, 2494, 2495, 2496, 2497,
    2502, 2503, 2504, 2489, 2490, 2491, 2505, 2506, 2507, 2445, 2439, 2441, 2455, 2435, 2433, 2470,
    2453, 2517, 2532, 2534, 2483, 2498, 2500, 2477, 2520, 2519, 2513, 2515, 2487, 2485, 2479, 2481,
    2511, 2475, 2473, 2542, 2509, 2517, 2532, 2534, 2483, 2498, 2500, 2477, 2520, 2519, 2513, 2515,
    2487, 2485, 2479, 2481, 2511, 2475, 2473, 2542, 2509, 2517, 2532, 2534, 2483, 2498, 2500, 2477,
    2520, 2519, 2513, 2515, 2487, 2485, 2479, 2481, 2511, 2475, 2473, 2542, 2509, 2517, 2532, 2534,
    2483, 2498, 2500, 2477, 2520, 2519, 2513, 2515, 2487, 2485, 2479, 2481, 2511, 2475, 2473, 2542,
    2509, 2517, 2532, 2534, 2483, 2498, 2500, 2477, 2520, 2519, 2513, 2515, 2487, 2485, 2479, 2481,
    2511, 2475, 2473, 2542, 2509, 2379, 6349, 6321, 6323, 6322, 6320, 6350, 2379, 6349, 6321, 6323,
    6322, 6320, 6350, 2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246, 2274,
    2273, 2264, 2267, 2234, 2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261, 2237, 2252, 2243, 2246,
    2274, 2273, 2264, 2267, 2234, 2461, 2466, 2468, 2443, 2448, 2450, 2437, 2522, 2526, 2527, 2528,
    2529, 2530, 2531, 2536, 2537, 2538, 2523, 2524, 2525, 2539, 2540, 2541, 2457, 2459, 2488, 2492,
    2493, 2494, 2495, 2496, 2497, 2502, 2503, 2504, 2489, 2490, 2491, 2505, 2506, 2507, 2445, 2439,
    2441, 2455, 2435, 2433, 2470, 2453, 2517, 2532, 2534, 2483, 2498, 2500, 2477, 2520, 2519, 2513,
    2515, 2487, 2485, 2479, 2481, 2511, 2475, 2473, 2542, 2509, 2517, 2532, 2534, 2483, 2498, 2500,
    2477, 2520, 2519, 2513, 2515, 2487, 2485, 2479, 2481, 2511, 2475, 2473, 2542, 2509, 2517, 2532,
    2534, 2483, 2498, 2500, 2477, 2520, 2519, 2513, 2515, 2487, 2485, 2479, 2481, 2511, 2475, 2473,
    2542, 2509, 2517, 2532, 2534, 2483, 2498, 2500, 2477, 2520, 2519, 2513, 2515, 2487, 2485, 2479,
    2481, 2511, 2475, 2473, 2542, 2509, 2517, 2532, 2534, 2483, 2498, 2500, 2477, 2520, 2519, 2513,
    2515, 2487, 2485, 2479, 2481, 2511, 2475, 2473, 2542, 2509, 2379, 6349, 6321, 6323, 6322, 6320,
    6350, 2379, 6349, 6321, 6323, 6322, 6320, 6350, 2270, 2277, 2280, 2249, 2255, 2258, 2240, 2261,
    2237, 2252, 2243, 2246, 2274, 2273, 2264, 2267, 2234, 2270, 2277, 2280, 2249, 2255, 2258, 2240,
    2261, 2237, 2252, 2243, 2246, 2274, 2273, 2264, 2267, 2234,
};
const s32 movie_opening_intro2_models[] = {
    2517, 2532, 2534, 2483, 2498, 2500, 2477, 2520, 2519, 2513, 2515, 2487, 2485, 2479, 2481, 2511,
    2475, 2473, 2542, 2509, 2517, 2532, 2534, 2483, 2498, 2500, 2477, 2520, 2519, 2513, 2515, 2487,
    2485, 2479, 2481, 2511, 2475, 2473, 2542, 2509, 2517, 2532, 2534, 2483, 2498, 2500, 2477, 2520,
    2519, 2513, 2515, 2487, 2485, 2479, 2481, 2511, 2475, 2473, 2542, 2509,
};
const s32 movie_opening_la1_models[] = {
    4403, 4405, 4411, 4397, 4399, 4410, 4394, 974, 978, 979, 980, 981, 982, 983, 986, 987, 988, 975,
    976, 977, 989, 990, 991, 4401, 4402, 951, 955, 956, 957, 958, 959, 960, 963, 964, 965, 952, 953,
    954, 966, 967, 968, 4395, 4396, 4400, 4393, 4392, 5810, 5811, 5812, 5813, 5814, 5815, 5816,
    5808, 5809, 5833, 5834, 5835, 5836, 5837, 5838, 5839, 5831, 5832, 5877, 5878, 5879, 5880, 5881,
    5882, 5883, 5875, 5876, 5889, 5890, 5891, 5892, 5893, 5894, 5895, 5887, 5888, 5910, 5911, 5912,
    5913, 5914, 5915, 5916, 5908, 5909, 5919, 5920, 5921, 5922, 5923, 5924, 5925, 5917, 5918, 5929,
    5930, 5931, 5932, 5933, 5934, 5935, 5927, 5928, 5794, 5795, 5796, 5797, 5798, 5799, 5800, 5792,
    5793, 5960, 5961, 5962, 5963, 5964, 5965, 5966, 5958, 5959, 5969, 5970, 5971, 5972, 5973, 5974,
    5975, 5967, 5968, 6016, 6017, 6018, 6019, 6020, 6021, 6022, 6014, 6015, 6253, 6254, 6255, 6256,
    6257, 6258, 6259, 6251, 6252, 5518, 5515, 5516, 5517, 5519, 5520, 5521, 5513, 5514, 5524, 5525,
    5526, 5527, 5528, 5529, 5530, 5522, 5523, 5579, 5580, 5581, 5582, 5583, 5584, 5585, 5577, 5578,
};
const s32 movie_opening_la2_models[] = {
    4403, 4405, 4411, 4397, 4399, 4410, 4394, 974, 978, 979, 980, 981, 982, 983, 986, 987, 988, 975,
    976, 977, 989, 990, 991, 4401, 4402, 951, 955, 956, 957, 958, 959, 960, 963, 964, 965, 952, 953,
    954, 966, 967, 968, 4395, 4396, 4400, 4393, 4392,
};
const s32 movie_opening_la3_models[] = {
    4403, 4405, 4411, 4397, 4399, 4410, 4394, 974, 978, 979, 980, 981, 982, 983, 986, 987, 988, 975,
    976, 977, 989, 990, 991, 4401, 4402, 951, 955, 956, 957, 958, 959, 960, 963, 964, 965, 952, 953,
    954, 966, 967, 968, 4395, 4396, 4400, 4393, 4392, 2270, 2277, 2280, 2249, 2255, 2258, 2240,
    2261, 2237, 2252, 2243, 2246, 2274, 2273, 2264, 2267, 2234, 2270, 2277, 2280, 2249, 2255, 2258,
    2240, 2261, 2237, 2252, 2243, 2246, 2274, 2273, 2264, 2267, 2234, 4424, 4426, 4427, 4417, 4419,
    4420, 4414, 974, 978, 979, 980, 981, 982, 983, 986, 987, 988, 975, 976, 977, 989, 990, 991,
    4422, 4423, 4421, 4413, 951, 955, 956, 957, 958, 959, 960, 963, 964, 965, 952, 953, 954, 966,
    967, 968, 4415, 4416, 4412,
};
const s32 movie_opening_la4_models[] = {
    2517, 2532, 2534, 2483, 2498, 2500, 2477, 2520, 2519, 2513, 2515, 2487, 2485, 2479, 2481, 2511,
    2475, 2473, 2542, 2509, 2517, 2532, 2534, 2483, 2498, 2500, 2477, 2520, 2519, 2513, 2515, 2487,
    2485, 2479, 2481, 2511, 2475, 2473, 2542, 2509, 2517, 2532, 2534, 2483, 2498, 2500, 2477, 2520,
    2519, 2513, 2515, 2487, 2485, 2479, 2481, 2511, 2475, 2473, 2542, 2509,
};
const s32 movie_opening_la5_models[] = {
    2517, 2532, 2534, 2483, 2498, 2500, 2477, 2520, 2519, 2513, 2515, 2487, 2485, 2479, 2481, 2511,
    2475, 2473, 2542, 2509, 2517, 2532, 2534, 2483, 2498, 2500, 2477, 2520, 2519, 2513, 2515, 2487,
    2485, 2479, 2481, 2511, 2475, 2473, 2542, 2509, 5258, 5263, 5265, 5243, 5246, 5248, 5239, 5250,
    5237, 5260, 5252, 5255, 5245, 5241, 5242, 5235, 3731, 3735, 3737, 3717, 3721, 3723, 3711, 3725,
    3709, 3733, 3727, 3729, 3719, 3713, 3715, 3707, 5173, 5181, 5179, 5185, 5191, 5175, 5195, 5193,
    5199, 5177, 5203, 5201, 5197, 5189, 5187, 5183, 3510, 3518, 3516, 3522, 3528, 3512, 3532, 3530,
    3536, 3514, 3540, 3538, 3534, 3526, 3524, 3520,
};
const s32 movie_opening_la3_shadows[] = {
    2841, 2843, 2844, 2834, 2836, 2837, 2831, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528,
    6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528,
    6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 2832, 2833, 2838, 2830, 2829, 2841, 2843,
    2844, 2834, 2836, 2837, 2831, 2838, 2830, 2835, 2832, 2833, 2842, 2842, 2839, 2840, 2829, 2841,
    2843, 2844, 2834, 2836, 2837, 2831, 2838, 2830, 2835, 2832, 2833, 2842, 2842, 2839, 2840, 2829,
    2841, 2843, 2844, 2834, 2836, 2837, 2831, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528,
    6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528,
    6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528, 6528,
};
const s32 movie_opening_la5_shadows[] = {
    2841, 2843, 2844, 2834, 2836, 2837, 2831, 2842, 2842, 2839, 2840, 2835, 2835, 2832, 2833, 2838,
    2830, 2829, 6528, 6528, 2841, 2843, 2844, 2834, 2836, 2837, 2831, 2842, 2842, 2839, 2840, 2835,
    2835, 2832, 2833, 2838, 2830, 2829, 6528, 6528, 2841, 2843, 2844, 2834, 2836, 2837, 2831, 2838,
    2830, 2842, 2839, 2840, 2835, 2832, 2833, 2829, 2841, 2843, 2844, 2834, 2836, 2837, 2831, 2838,
    2830, 2842, 2839, 2840, 2835, 2832, 2833, 2829, 2829, 2833, 2832, 2835, 2838, 2830, 2840, 2839,
    2842, 2831, 2844, 2843, 2841, 2837, 2836, 2834, 2829, 2833, 2832, 2835, 2838, 2830, 2840, 2839,
    2842, 2831, 2844, 2843, 2841, 2837, 2836, 2834,
};
const s32 movie_opening_desert1_models[] = {
    5543, 5545, 5546, 5542, 5544, 6005, 6004, 5547, 5548, 6003,
};
const s32 movie_opening_desert2_models[] = {
    4514, 4526, 4527, 4491, 4503, 4504, 4488, 4511, 4487, 4516, 4520, 4521, 4522, 4523, 4524, 4525,
    4528, 4529, 4530, 4517, 4518, 4519, 4531, 4532, 4533, 4512, 4513, 4493, 4497, 4498, 4499, 4500,
    4501, 4502, 4505, 4506, 4507, 4494, 4495, 4496, 4508, 4509, 4510, 4489, 4490, 4485, 5543, 5545,
    5546, 5542, 5544, 6005, 6004, 5547, 5548, 6003,
};
const s32 movie_opening_desert3_models[] = {
    4514, 4526, 4527, 4491, 4503, 4504, 4488, 4511, 4487, 4516, 4520, 4521, 4522, 4523, 4524, 4525,
    4528, 4529, 4530, 4517, 4518, 4519, 4531, 4532, 4533, 4512, 4513, 4493, 4497, 4498, 4499, 4500,
    4501, 4502, 4505, 4506, 4507, 4494, 4495, 4496, 4508, 4509, 4510, 4489, 4490, 4485, 5803, 5805,
    5806, 5802, 5804, 5976, 5998, 5999, 6000, 6001, 6002, 5789, 5790, 5791, 5991, 5992, 5993, 5979,
    5980, 5981, 5982, 5983, 5977, 5978, 5997, 5994, 5995, 5996, 5986, 5987, 5988, 5989, 5990, 5984,
    5985, 2891, 2892, 2893, 2894, 5587, 5543, 5545, 5546, 5542, 5544, 6005, 6004, 5547, 5548, 6003,
    6528, 40, 3706,
};
const s32 movie_opening_desert4_models[] = {
    6010, 6012, 6013, 6009, 6011, 6325, 6327, 6328, 6324, 6326, 4480, 4482, 4483, 4473, 4475, 4476,
    4470, 4477, 4484, 4481, 4469, 4478, 4479, 4474, 4471, 4472, 4468, 4514, 4526, 4527, 4491, 4503,
    4504, 4488, 4511, 4487, 4515, 4486, 4512, 4513, 4492, 4489, 4490, 4485, 5543, 5545, 5546, 5542,
    5544, 6005, 6004, 5547, 5548, 6003,
};
const s32 movie_ending1_models[] = {
    5533, 5536, 5537, 5532, 5535, 5540, 5541, 5538, 5539, 5534, 6010, 6012, 6013, 6009, 6011, 6325,
    6327, 6328, 6324, 6326, 4480, 4482, 4483, 4473, 4475, 4476, 4470, 4477, 4484, 4481, 4469, 4478,
    4479, 4474, 4471, 4472, 4468, 4514, 4526, 4527, 4491, 4503, 4504, 4488, 4511, 4487, 4515, 4486,
    4512, 4513, 4492, 4489, 4490, 4485,
};
const s32 movie_ending2_models[] = {
    5533, 5536, 5537, 5532, 5535, 5540, 5541, 5538, 5539, 5534, 6010, 6012, 6013, 6009, 6011, 6325,
    6327, 6328, 6324, 6326, 4480, 4482, 4483, 4473, 4475, 4476, 4470, 4477, 4484, 4481, 4469, 4478,
    4479, 4474, 4471, 4472, 4468, 4514, 4526, 4527, 4491, 4503, 4504, 4488, 4511, 4487, 4515, 4486,
    4512, 4513, 4492, 4489, 4490, 4485,
};
const s32 movie_ending3_models[] = {
    6010, 6012, 6013, 6009, 6011, 6325, 6327, 6328, 6324, 6326, 5533, 5536, 5537, 5532, 5535, 5540,
    5541, 5538, 5539, 5534, 4319, 4318,
};
const s32 movie_ending4_models[] = {
    6010, 6012, 6013, 6009, 6011, 6325, 6327, 6328, 6324, 6326, 5533, 5536, 5537, 5532, 5535, 5540,
    5541, 5538, 5539, 5534, 4319, 4318,
};
const s32 movie_ending5_models[] = {
    6010, 6012, 6013, 6009, 6011, 6325, 6327, 6328, 6324, 6326, 5533, 5536, 5537, 5532, 5535, 5540,
    5541, 5538, 5539, 5534, 4319, 4318,
};
const s32 movie_ending6_models[] = {
    4319, 4318, 6010, 6012, 6013, 6009, 6011, 6325, 6327, 6328, 6324, 6326, 5533, 5536, 5537, 5532,
    5535, 5540, 5541, 5538, 5539, 5534,
};
const s32 movie_flame_models[] = {
    330, 331, 332, 333, 334, 335, 336, 337, 338, 339, 340, 341, 342, 343, 344, 345,
};
const s32 movie_flame_flash_models[] = {
    362, 363, 364, 365, 366, 367, 368, 369, 370, 371,
};
const s32 movie_engine_inner_models[] = {
    372, 373, 374, 375, 376, 377, 378, 379, 380, 381, 382, 383, 384, 385, 386, 387,
};
const s32 movie_engine_outer_models[] = {
    330, 331, 332, 333, 334, 335, 336, 337, 338, 339, 340, 341, 342, 343, 344, 345,
};
const s32 movie_jet_models[] = {
    1676, 1677, 1678, 1679, 1680, 1681, 1682, 1683,
};

f32 movie_shadow_draw(const s32 *models, const MotionData *data, f32 time, f32 rate, f32 floor)
{
    u32 count, loop, frame, frames, i, word;
    s32 stride;
    f32 step, x, y, z;
    const s16 *turns;
    const f32 *values;
    s32 flags, rotation_x, rotation_y, rotation_z;

    count = *data++;
    word = *data++;
    frames = word & 0xFFFF;
    loop = *data++;
    step = *data++;
    step = step / 60.0f * rate;
    stride = frames + (word & 1);
    frame = time;
    turns = (const s16 *)data;
    if (frame < frames) {
        for (i = 0; i < count; i++) {
            flags = *turns;
            turns += 2;
            READ_ANGLE(rotation_x, TRACK_ONE_ANGLE_X)
            READ_ANGLE(rotation_y, TRACK_ONE_ANGLE_Y)
            READ_ANGLE(rotation_z, TRACK_ONE_ANGLE_Z)
            values = (const f32 *)turns;
            READ_VALUE(x, TRACK_ONE_PLACE_X)
            READ_VALUE(y, TRACK_ONE_PLACE_Y)
            READ_VALUE(z, TRACK_ONE_PLACE_Z)
            if (flags & TRACK_HAS_SCALE) {
                mat_push();
                mat_translate(x, y, z);
                if (rotation_z)
                    mat_rotate_z(rotation_z);
                if (rotation_y)
                    mat_rotate_y(rotation_y);
                if (rotation_x)
                    mat_rotate_x(rotation_x);
                READ_VALUE(x, TRACK_ONE_SCALE_X)
                READ_VALUE(y, TRACK_ONE_SCALE_Y)
                READ_VALUE(z, TRACK_ONE_SCALE_Z)
                if (x != 0.0f || y != 0.0f || z != 0.0f) {
                    mat_scale(x, y, z);
                    model_draw(*models++);
                }
            } else {
                mat_push();
                mat_translate(0.0f, floor, 0.0f);
                mat_scale(1.0f, 0.01f, 1.0f);
                mat_translate(x, y, z);
                if (rotation_z)
                    mat_rotate_z(rotation_z);
                if (rotation_y)
                    mat_rotate_y(rotation_y);
                if (rotation_x)
                    mat_rotate_x(rotation_x);
                model_draw(*models++);
            }
            mat_pop();
            turns = (const s16 *)values;
        }
    }

    time += step;
    if (time >= frames)
        time -= frames - loop;
    return time;
}

void movie_next_cut_after(u16 time)
{
    if (movie_cut_frame++ < time)
        return;
    movie_cut++;
    movie_cut_frame = 0;
    movie_motion_time = 0.0f;
}

void movie_next_cut(void)
{
    movie_cut++;
    movie_cut_frame = 0;
    movie_motion_time = 0.0f;
}

void movie_direction_to_angles(Vec *direction, Angles *rotation)
{
    f32 length = square_root(direction->x * direction->x + direction->z * direction->z);

    rotation->x = atan2_angle(direction->y, length);
    rotation->y = atan2_angle(-direction->x, direction->z);
    rotation->z = 0;
}

void movie_unfreeze_props(void)
{
    game_flags = (game_flags | GAME_STOP_ALL) ^ (GAME_STOP_VEHICLES | GAME_STOP_EFFECTS);
}

static __inline__ void movie_next_frame(f32 time)
{
    movie_cut_frame++;
    if (time > movie_motion_time) {
        if (!movie_paused)
            movie_motion_time = time;
    } else {
        movie_next_cut();
    }
}

void movie_cut_play(s32 cut, s32 bank, f32 floor, const CameraPath *path, const s32 *models, const s32 *shadows,
    const MotionData *motion, Run draw)
{
    f32 time;
    Vec eye;
    Vec target;
    f32 roll;
    f32 fov;

    MOVE_CAMERA(path)
    rom_bank_select(bank);
    time = motion_draw_models(models, motion, movie_motion_time, 1.0f);
    if (shadows)
        movie_shadow_draw(shadows, motion, movie_motion_time, 1.0f, floor);
    if (draw)
        draw();
    movie_next_frame(time);
}

void movie_cut_play_hooks(s32 cut, s32 bank, f32 floor, const CameraPath *path, const s32 *models, const s32 *shadows,
    const MotionData *motion, Run draw, Hook *hooks)
{
    f32 time;
    Vec eye;
    Vec target;
    f32 roll;
    f32 fov;

    MOVE_CAMERA(path)
    rom_bank_select(bank);
    time = motion_draw_models_hooked(models, motion, movie_motion_time, 1.0f, hooks);
    if (shadows)
        movie_shadow_draw(shadows, motion, movie_motion_time, 1.0f, floor);
    if (draw)
        draw();
    movie_next_frame(time);
}

void movie_marker_set(Vec *position)
{
    movie_marker_position = *position;
}

void movie_marker_run(void)
{
    if (pads[1].held & PAD_RIGHT)
        movie_marker_position.x += 1.0;
    if (pads[1].held & PAD_LEFT)
        movie_marker_position.x -= 1.0;
    if (pads[1].held & PAD_BUTTON2) {
        if (pads[1].held & PAD_UP)
            movie_marker_position.y += 1.0;
        if (pads[1].held & PAD_DOWN)
            movie_marker_position.y -= 1.0;
    } else {
        if (pads[1].held & PAD_UP)
            movie_marker_position.z += 1.0;
        if (pads[1].held & PAD_DOWN)
            movie_marker_position.z -= 1.0;
    }
    mat_push_unit();
    translate(&movie_marker_position);
    mat_scale(3.0f, 3.0f, 3.0f);
    model_draw(MODEL_MARKER);
    mat_pop();
    text_locate(5, 31);
    text_printf("X:%f Y:%f Z:%f", movie_marker_position.x, movie_marker_position.y, movie_marker_position.z);
}

void movie_jets_draw(s32 number, Vec *position, Angles *rotation, f32 time)
{
    Vec place;
    Vec scale = { 0.2f, 1.0f, 3.0f };
    s32 model = movie_jet_models[(u32)(s32)time % 7];

    DRAW_JETS
}

void movie_engine_draw(s32 number, Vec *position, Angles *rotation, f32 time)
{
    Vec scale = { 1.7f, 1.7f, 1.7f };
    s32 model = movie_engine_outer_models[(u32)(s32)time % 15];

    PLACE(position, rotation)
    ENGINE(2226, scale, model)
    mat_pop();
}

void movie_small_engine_draw(s32 number, Vec *position, Angles *rotation, f32 time)
{
    Vec scale = { 0.9f, 0.7f, 0.9f };
    s32 model = movie_engine_outer_models[(u32)(s32)time % 15];

    PLACE(position, rotation)
    ENGINE(2226, scale, model)
    mat_pop();
}

void movie_water_spray_create(s32 number, Vec *position, Angles *rotation, f32 time)
{
    Vec place = *position;
    Vec size;

    place.y = 80.0f;
    if (!(game_flags & GAME_STOP_EFFECTS)) {
        if (!((s32)time & 1)) {
            size.x = 5.0f;
            size.y = 8.0f;
            size.z = 5.0f;
            ground_effect_show_at(&place, FLIPBOOK_WATER_WAKE, rotation->y, &size);
        }
    }
}

void movie_flames_draw(s32 number, Vec *position, Angles *rotation, f32 time)
{
    s32 model = movie_flame_models[movie_cut_frame % 15];

    PLACE(position, rotation)
    BEGIN_FLAME(1.992f, 96)
    END_FLAME
    BEGIN_FLAME(-1.992f, -96)
    END_FLAME
    mat_pop();
}

void movie_growing_flames_draw(s32 number, Vec *position, Angles *rotation, f32 time)
{
    f32 length = 1.0f;
    s32 model = movie_flame_models[movie_cut_frame % 15];

    if (time >= 275.0 && time < 285.0)
        model = movie_flame_flash_models[(movie_cut_frame - 275) % 9];
    if (time >= 275.0)
        length = (time - 274.0) * 0.07 + 1.0;
    PLACE(position, rotation)
    BEGIN_FLAME(1.992f, 96)
    mat_scale(length * 0.1 + 0.9, length, length * 0.1 + 0.9);
    END_FLAME
    BEGIN_FLAME(-1.992f, -96)
    mat_scale(length * 0.1 + 0.9, length, length * 0.1 + 0.9);
    END_FLAME
    mat_pop();
}

void movie_engine_boost_draw(s32 number, Vec *position, Angles *rotation, f32 time)
{
    Vec place;
    Vec inner = { 0.0f, 0.0f, 0.0f };
    Vec outer = { 0.0f, 0.0f, 0.0f };
    s32 inner_mesh, outer_mesh;

    inner_mesh = movie_engine_inner_models[(u32)((s32)time - 650) % 15];
    outer_mesh = movie_engine_outer_models[(u32)((s32)time - 650) % 15];
    if (time >= 650.0) {
        inner.x = 3.0 - (time - 650.0) * 0.08;
        inner.y = 8.0 - (time - 650.0) * 0.15;
        inner.z = 3.0 - (time - 650.0) * 0.08;
        outer.x = 6.0 - (time - 650.0) * 0.06;
        outer.y = (time - 650.0) * 0.06 + 6.0;
        outer.z = 6.0 - (time - 650.0) * 0.06;
    }
    DRAW_ENGINES
}

void movie_late_engine_boost_draw(s32 number, Vec *position, Angles *rotation, f32 time)
{
    Vec place;
    Vec inner = { 0.0f, 0.0f, 0.0f };
    Vec outer = { 0.0f, 0.0f, 0.0f };
    s32 inner_mesh, outer_mesh;

    inner_mesh = movie_engine_inner_models[(u32)((s32)time - 675) % 15];
    outer_mesh = movie_engine_outer_models[(u32)((s32)time - 675) % 15];
    if (time >= 675.0) {
        inner.x = 4.0 - (time - 675.0) * 0.08;
        inner.y = 10.0 - (time - 675.0) * 0.15;
        inner.z = 4.0 - (time - 675.0) * 0.08;
        outer.x = 6.0 - (time - 675.0) * 0.4;
        outer.y = (time - 675.0) * 0.1 + 0.5;
        outer.z = 6.0 - (time - 675.0) * 0.4;
    }
    DRAW_ENGINES
}

void movie_jets_boost_draw(s32 number, Vec *position, Angles *rotation, f32 time)
{
    Vec place;
    Vec scale = { 0.0f, 0.0f, 0.0f };
    s32 model = movie_jet_models[(u32)(s32)time % 7];

    if (time >= 480.0) {
        scale.x = 0.2f;
        scale.y = 0.8f;
        scale.z = 2.0 - (time - 550.0) * 0.025;
    }
    NOT_NEGATIVE(scale.x)
    NOT_NEGATIVE(scale.y)
    NOT_NEGATIVE(scale.z)
    DRAW_JETS
}

void movie_late_jets_boost_draw(s32 number, Vec *position, Angles *rotation, f32 time)
{
    Vec place;
    Vec scale = { 0.0f, 0.0f, 0.0f };
    s32 model = movie_jet_models[(u32)(s32)time % 7];

    if (time >= 500.0) {
        scale.x = 0.2f;
        scale.y = 0.8f;
        scale.z = 2.0 - (time - 570.0) * 0.025;
    }
    NOT_NEGATIVE(scale.x)
    NOT_NEGATIVE(scale.y)
    NOT_NEGATIVE(scale.z)
    DRAW_JETS
}

void movie_turned_model_draw(s32 number, Vec *position, Angles *rotation, f32 time)
{
    PLACE(position, rotation)
    mat_rotate_y(0x4000);
    model_draw(MODEL_TURNED);
    mat_pop();
}

void movie_ground_smoke_create(s32 number, Vec *position, Angles *rotation, f32 time)
{
    Vec place = *position;

    place.y = 0.5f;
    if ((s32)time % 30 == 0)
        CREATE_EFFECT(&place, FLIPBOOK_GROUND_SMOKE, 0.8f);
}

static const u32 flag_polygons[FLAG_FRAMES] = {
    4075, 4137, 4154, 4138, 4106, 4060, 4023, 4007,
    4021, 4091, 4149, 4163, 4153, 4141, 4120, 4062,
    4019, 3938, 3865, 3861, 3914, 3909, 3904, 3941,
    4021, 4013, 3930, 3874, 3818, 3894, 4075
};

Hook movie_la_start2_hooks[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    movie_jets_draw, 0, 0, 0, movie_engine_draw, movie_jets_draw, 0, 0, 0, movie_engine_draw,
};
Hook movie_la_middle_hooks[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    movie_jets_draw, 0, 0, 0, 0, movie_jets_draw, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0,
};
Hook movie_vegas_start2_hooks[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    movie_jets_draw, 0, 0, 0, movie_engine_draw, movie_jets_draw, 0, 0, 0, movie_engine_draw,
};
Hook movie_alcatraz_start2_hooks[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    movie_jets_draw, 0, 0, movie_water_spray_create, movie_engine_draw, movie_jets_draw, 0, 0,
    movie_water_spray_create, movie_engine_draw,
};
Hook movie_yosemite_start_hooks[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, movie_jets_draw, 0, 0, 0, movie_engine_draw, movie_jets_draw, 0,
    0, 0, movie_engine_draw, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0,
};
Hook movie_valley_start2_hooks[] = {
    movie_jets_draw, 0, 0, 0, movie_engine_draw, movie_jets_draw, 0, 0, 0, movie_engine_draw, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
Hook movie_opening_intro1_hooks[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, movie_growing_flames_draw, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, movie_growing_flames_draw, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    movie_growing_flames_draw, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    movie_growing_flames_draw, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    movie_growing_flames_draw, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    movie_growing_flames_draw, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
Hook movie_opening_intro2_hooks[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, movie_flames_draw, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, movie_flames_draw, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    movie_flames_draw, 0, 0,
};
Hook movie_opening_la4_hooks[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, movie_flames_draw, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, movie_flames_draw, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    movie_flames_draw, 0, 0,
};
Hook movie_opening_la5_hooks[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, movie_flames_draw, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, movie_flames_draw, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0,
};
Hook movie_opening_desert3_hooks[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, movie_turned_model_draw, 0,
    0,
};
Hook movie_opening_desert4_hooks[] = {
    movie_jets_boost_draw, 0, 0, 0, movie_engine_boost_draw, movie_late_jets_boost_draw, 0, 0, 0,
    movie_engine_boost_draw, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
Hook movie_ending1_hooks[] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, movie_jets_draw, 0, 0, 0, movie_small_engine_draw, movie_jets_draw, 0, 0,
    0, movie_small_engine_draw, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
};
Hook movie_ending3_hooks[] = {
    movie_jets_draw, 0, 0, 0, movie_small_engine_draw, movie_jets_draw, 0, 0, 0, movie_small_engine_draw, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
Hook movie_ending5_hooks[] = {
    movie_jets_draw, 0, 0, 0, movie_small_engine_draw, movie_jets_draw, 0, 0, 0, movie_small_engine_draw, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
Hook movie_ending6_hooks[] = {
    0, 0, movie_jets_draw, 0, 0, 0, movie_small_engine_draw, movie_jets_draw, 0, 0, 0,
    movie_small_engine_draw, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};
u32 movie_flag_frame1[] = {
#include "assets/0071CE34.inc"
};
u32 movie_flag_frame2[] = {
#include "assets/0071D76C.inc"
};
u32 movie_flag_frame3[] = {
#include "assets/0071E0A4.inc"
};
u32 movie_flag_frame4[] = {
#include "assets/0071EA54.inc"
};
u32 movie_flag_frame5[] = {
#include "assets/0071F440.inc"
};
u32 movie_flag_frame6[] = {
#include "assets/0071FEA4.inc"
};
u32 movie_flag_frame7[] = {
#include "assets/00720908.inc"
};
u32 movie_flag_frame8[] = {
#include "assets/0072136C.inc"
};
u32 movie_flag_frame9[] = {
#include "assets/00721E48.inc"
};
u32 movie_flag_frame10[] = {
#include "assets/00722960.inc"
};
u32 movie_flag_frame11[] = {
#include "assets/007234B4.inc"
};
u32 movie_flag_frame12[] = {
#include "assets/00724044.inc"
};
u32 movie_flag_frame13[] = {
#include "assets/00724C4C.inc"
};
u32 movie_flag_frame14[] = {
#include "assets/007257A0.inc"
};
u32 movie_flag_frame15[] = {
#include "assets/007262F4.inc"
};
u32 movie_flag_frame16[] = {
#include "assets/00726EFC.inc"
};
u32 movie_flag_frame17[] = {
#include "assets/00727AC8.inc"
};
u32 movie_flag_frame18[] = {
#include "assets/007287C0.inc"
};
u32 movie_flag_frame19[] = {
#include "assets/007294B8.inc"
};
u32 movie_flag_frame20[] = {
#include "assets/0072A174.inc"
};
u32 movie_flag_frame21[] = {
#include "assets/0072AD7C.inc"
};
u32 movie_flag_frame22[] = {
#include "assets/0072BAB0.inc"
};
u32 movie_flag_frame23[] = {
#include "assets/0072C730.inc"
};
u32 movie_flag_frame24[] = {
#include "assets/0072D428.inc"
};
u32 movie_flag_frame25[] = {
#include "assets/0072DF04.inc"
};
u32 movie_flag_frame26[] = {
#include "assets/0072EA94.inc"
};
u32 movie_flag_frame27[] = {
#include "assets/0072F660.inc"
};
u32 movie_flag_frame28[] = {
#include "assets/007301F0.inc"
};
u32 movie_flag_frame29[] = {
#include "assets/00730D08.inc"
};
u32 movie_flag_frame30[] = {
#include "assets/007317E4.inc"
};
u32 movie_flag_frame31[] = {
#include "assets/007320E0.inc"
};
s32 movie_flag_mesh_loaded = 0;

s32 movie_flag_mesh_load(s32 address)
{
    movie_flag_mesh_address = address;
    movie_flag_mesh_size = FLAG_MESH_SIZE;
    LOAD_FLAG_FRAME(movie_flag_frame1)
    LOAD_FLAG_FRAME(movie_flag_frame2)
    LOAD_FLAG_FRAME(movie_flag_frame3)
    LOAD_FLAG_FRAME(movie_flag_frame4)
    LOAD_FLAG_FRAME(movie_flag_frame5)
    LOAD_FLAG_FRAME(movie_flag_frame6)
    LOAD_FLAG_FRAME(movie_flag_frame7)
    LOAD_FLAG_FRAME(movie_flag_frame8)
    LOAD_FLAG_FRAME(movie_flag_frame9)
    LOAD_FLAG_FRAME(movie_flag_frame10)
    LOAD_FLAG_FRAME(movie_flag_frame11)
    LOAD_FLAG_FRAME(movie_flag_frame12)
    LOAD_FLAG_FRAME(movie_flag_frame13)
    LOAD_FLAG_FRAME(movie_flag_frame14)
    LOAD_FLAG_FRAME(movie_flag_frame15)
    LOAD_FLAG_FRAME(movie_flag_frame16)
    LOAD_FLAG_FRAME(movie_flag_frame17)
    LOAD_FLAG_FRAME(movie_flag_frame18)
    LOAD_FLAG_FRAME(movie_flag_frame19)
    LOAD_FLAG_FRAME(movie_flag_frame20)
    LOAD_FLAG_FRAME(movie_flag_frame21)
    LOAD_FLAG_FRAME(movie_flag_frame22)
    LOAD_FLAG_FRAME(movie_flag_frame23)
    LOAD_FLAG_FRAME(movie_flag_frame24)
    LOAD_FLAG_FRAME(movie_flag_frame25)
    LOAD_FLAG_FRAME(movie_flag_frame26)
    LOAD_FLAG_FRAME(movie_flag_frame27)
    LOAD_FLAG_FRAME(movie_flag_frame28)
    LOAD_FLAG_FRAME(movie_flag_frame29)
    LOAD_FLAG_FRAME(movie_flag_frame30)
    LOAD_FLAG_FRAME(movie_flag_frame31)
    movie_flag_mesh_loaded = 10;
    return address;
}

void movie_la_boss_explosions_create(void)
{
    Vec place;

    if ((movie_cut_frame & 15) == 0) {
        place.x = 45.0f;
        place.y = random_range(0, 100) * 0.01 + 724.0;
        place.z = 2900.0f;
        CREATE_EFFECT(&place, FLIPBOOK_MOVIE_EXPLOSION, 2.0f);
    }
    if (movie_cut_frame % 30 == 0) {
        Vec place;

        place.x = 45.0f;
        place.y = random_range(0, 100) * 0.01 + 725.0;
        place.z = 2900.0f;
    }
}

void movie_la_start1_run(void)
{
    Vec place;

    movie_cut_play(CUT_LA_START1, BANK_OTHER_DATA, 0.5f, movie_la_start_1_path, movie_la_start1_models,
        movie_la_start1_shadows,
        movie_la_start_1_motion, 0);
    switch (movie_cut_frame) {
    case 95:
        place.x = -1164.94f;
        place.y = 14.4416f;
        place.z = -780.7668f;
        CREATE_EFFECT(&place, FLIPBOOK_DUST_HIT, 0.2f);
        break;
    case 131:
        place.x = -1164.27f;
        place.y = 13.0336f;
        place.z = -791.3865f;
        CREATE_EFFECT(&place, FLIPBOOK_DUST_HIT, 0.22f);
        break;
    case 50:
        place.x = -1105.1f;
        place.y = -0.1f;
        place.z = -820.1f;
        CREATE_EFFECT(&place, FLIPBOOK_FIRE_CLOUD, 6.0f);
        flipbook_create(&place, &vec_zero, 0, FLIPBOOK_SMOKE_CLOUD, 1.5f);
        sound_play(SE_MOVIE_LA_EXPLOSION_1);
        explosion_sound_play(&place);
        break;
    case 56:
        place.x = -1105.1f;
        place.y = 20.0f;
        place.z = -820.1f;
        CREATE_EFFECT(&place, FLIPBOOK_FIRE_CLOUD, 6.0f);
        flipbook_create(&place, &vec_zero, 0, FLIPBOOK_SMOKE_CLOUD, 1.5f);
        sound_play(SE_MOVIE_LA_EXPLOSION_2);
        break;
    case 10:
    case 65:
    case 138:
    case 168:
        sound_play(SE_MOVIE_LA_1);
        break;
    case 98:
    case 108:
    case 148:
        sound_play(SE_MOVIE_LA_2);
        break;
    case 220:
        sound_play(SE_MOVIE_LA_4);
        break;
    case 5:
        sound_play(SE_MOVIE_LA_3);
        break;
    }
}

void movie_la_start2_run(void)
{
    movie_cut_play_hooks(CUT_LA_START2, BANK_OTHER_DATA, 0.5f, movie_la_start_2_path, movie_la_start2_models,
        movie_la_start2_shadows, movie_la_start_2_motion, 0, movie_la_start2_hooks);
    if (movie_cut_frame == 1)
        sound_play(SE_MOVIE_FLY_BY);
}

void movie_la_middle_run(void)
{
    movie_cut_play_hooks(CUT_LA_MIDDLE, BANK_OTHER_DATA, 0.5f, movie_la_middle_path, movie_la_middle_models,
        movie_la_middle_shadows, movie_la_middle_motion, 0, movie_la_middle_hooks);
    if (movie_cut_frame == 1)
        sound_play(SE_MOVIE_FLY_BY);
}

void movie_la_boss_run(void)
{
    movie_cut_play(CUT_LA_BOSS, BANK_OTHER_DATA, 718.0f, movie_la_boss_path, movie_la_boss_models,
        movie_la_boss_shadows,
        movie_la_boss_motion, movie_la_boss_explosions_create);
    switch (movie_cut_frame) {
    case 1:
        sound_play(SE_MOVIE_LA_BOSS_1);
        break;
    case 75:
        sound_play(SE_MOVIE_LA_BOSS_VOICE);
        break;
    case 244:
        sound_play(SE_MOVIE_LA_BOSS_3);
        break;
    case 247:
        sound_play(SE_MOVIE_LA_BOSS_2);
        break;
    }
}

void movie_vegas_start1_run(void)
{
    movie_cut_play(CUT_VEGAS_START1, BANK_OTHER_DATA, 0.5f, movie_vegas_start_1_path, movie_vegas_start1_models, 0,
        movie_vegas_start_1_motion, 0);
    switch (movie_cut_frame) {
    case 1:
        sound_play(SE_MOVIE_VEGAS_1);
        break;
    case 200:
        sound_play(SE_MOVIE_VEGAS_2);
        break;
    case 80:
        sound_play(SE_MOVIE_VEGAS_3);
        break;
    case 90:
        sound_play(SE_MOVIE_VEGAS_4);
        break;
    case 100:
        sound_play(SE_MOVIE_VEGAS_5);
        break;
    case 105:
        sound_play(SE_MOVIE_VEGAS_6);
        break;
    case 130:
        sound_play(SE_MOVIE_VEGAS_3);
        break;
    case 150:
        sound_play(SE_MOVIE_VEGAS_4);
        break;
    case 160:
        sound_play(SE_MOVIE_VEGAS_5);
        break;
    case 198:
        sound_play(SE_MOVIE_VEGAS_7);
        break;
    case 210:
        sound_play(SE_MOVIE_VEGAS_7);
        break;
    case 269:
        sound_play(SE_MOVIE_VEGAS_8);
        break;
    }
}

void movie_vegas_start2_run(void)
{
    movie_cut_play_hooks(CUT_VEGAS_START2, BANK_OTHER_DATA, 0.5f, movie_vegas_start_2_path,
        movie_vegas_start2_models,
        movie_vegas_start2_models, movie_vegas_start_2_motion, 0, movie_vegas_start2_hooks);
    if (movie_cut_frame == 1)
        sound_play(SE_MOVIE_FLY_BY);
}

void movie_alcatraz_start1_scene_draw(void)
{
    s32 models[] = {
        2846, 2847, 2848, 2849, 2850, 2851, 2852, 2853, 2854,
        2855, 2856, 2857, 2858, 2859, 2860, 2861, 2862, 2863,
        2864, 2865, 2866, 2867, 2868, 2869, 2870, 2871, 2872,
        2873, 2874, 2875, 2876, 2877, 2878, 2879, 2880, 2881,
        2882, 2883, 2884, 2885, 2886, 2887, 2888, 2889, 2890
    };
    Vec places[] = {
        { -2361.4f, 71.5f, -3575.4f },
        { -2285.5f, 71.5f, -3549.7f },
        { -2373.8f, 71.5f, -3549.7f },
        { -2315.9f, 71.5f, 3589.6f },
        { -0.2329f, -500.299f, 8.5744f },
        { 15.439f, -508.748f, 18.415f }
    };

    if (movie_cut_frame > 111) {
        mat_push_unit();
        model_draw(models[movie_cut_frame % 45]);
        mat_pop();
    }

    switch (movie_cut_frame) {
    case 1:
        light_select(LIGHT_ALCATRAZ_MOVIE);
        break;
    case 224:
        CREATE_EFFECT(&places[0], FLIPBOOK_WATER_ENTER_SPLASH, 1.0f);
        break;
    case 228:
        CREATE_EFFECT(&places[1], FLIPBOOK_WATER_ENTER_SPLASH, 1.0f);
        break;
    case 234:
        CREATE_EFFECT(&places[2], FLIPBOOK_WATER_ENTER_SPLASH, 1.0f);
        break;
    case 239:
        CREATE_EFFECT(&places[3], FLIPBOOK_WATER_ENTER_SPLASH, 1.0f);
        break;
    case 120:
    case 160:
        CREATE_EFFECT(&places[4], FLIPBOOK_UNDER_WATER, 1.0f);
        break;
    case 111:
        CREATE_EFFECT(&places[5], FLIPBOOK_UNDER_WATER, 1.0f);
        break;
    }
}

void movie_alcatraz_scene_start(void)
{
    if (movie_cut_frame == 1)
        light_select(LIGHT_ALCATRAZ_MOVIE);
}

void movie_alcatraz_start1_run(void)
{
    movie_cut_play(CUT_ALCATRAZ_START1, BANK_OTHER_DATA, 0.5f, movie_alcatraz_start_1_path,
        movie_alcatraz_start1_models, 0,
        movie_alcatraz_start_1_motion, movie_alcatraz_start1_scene_draw);
    switch (movie_cut_frame) {
    case 1:
        sound_play(SE_MOVIE_ALCATRAZ_1);
        break;
    case 200:
        sound_play(SE_MOVIE_ALCATRAZ_2);
        break;
    case 224:
    case 228:
    case 234:
    case 239:
        sound_play(SE_MOVIE_ALCATRAZ_SPLASH);
        break;
    }
}

void movie_alcatraz_start2_run(void)
{
    movie_cut_play_hooks(CUT_ALCATRAZ_START2, BANK_OTHER_DATA, 0.5f, movie_alcatraz_start_2_path,
        movie_alcatraz_start2_models, 0,
        movie_alcatraz_start_2_motion, 0, movie_alcatraz_start2_hooks);
    if (movie_cut_frame == 1)
        sound_play(SE_MOVIE_ALCATRAZ_FLY_BY);
}

void movie_alcatraz_middle_run(void)
{
    movie_cut_play(CUT_ALCATRAZ_MIDDLE, BANK_OTHER_DATA, 100.5f, movie_alcatraz_middle_path,
        movie_alcatraz_middle_models,
        movie_alcatraz_middle_shadows, movie_alcatraz_middle_motion, 0);
}

void movie_yosemite_scene_draw(void)
{
    mat_push_unit();
    model_draw_address(MESH_YOSEMITE_SCENE);
    mat_pop();
}

void movie_yosemite_start_run(void)
{
    Vec direction = { 0.3484497f, -0.6705017f, 0.670517f };

    SET_LIGHT(direction, 0.8945312f, 0.7226562f)
    movie_cut_play_hooks(CUT_YOSEMITE_START, BANK_OTHER_DATA, -1114.5f, movie_yosemite_start_path,
        movie_yosemite_start_models,
        movie_yosemite_start_shadows, movie_yosemite_start_motion, movie_yosemite_scene_draw,
        movie_yosemite_start_hooks);
    if (movie_cut_frame == 80)
        sound_play(SE_MOVIE_FLY_BY);
}

void movie_valley_start1_run(void)
{
    movie_cut_play(CUT_VALLEY_START1, BANK_OTHER_DATA, 0.5f, movie_valley_start_1_path,
        movie_valley_start1_models, 0,
        movie_valley_start_1_motion, movie_unfreeze_props);
    switch (movie_cut_frame) {
    case 155:
    case 185:
    case 215:
        sound_play(SE_MOVIE_VALLEY_2);
        break;
    case 170:
    case 230:
        sound_play(SE_MOVIE_VALLEY_3);
        break;
    case 160:
    case 205:
        sound_play(SE_MOVIE_VALLEY_4);
        break;
    case 165:
        sound_play(SE_MOVIE_VALLEY_1);
        break;
    case 280:
        sound_stop_effects();
        break;
    }
}

void movie_valley_start2_run(void)
{
    movie_cut_play_hooks(CUT_VALLEY_START2, BANK_OTHER_DATA, 0.5f, movie_valley_start_2_path,
        movie_valley_start2_models, 0,
        movie_valley_start_2_motion, movie_unfreeze_props, movie_valley_start2_hooks);
    switch (movie_cut_frame) {
    case 3:
        sound_play(SE_MOVIE_FLY_BY);
        break;
    case 50:
        sound_play(SE_MOVIE_VALLEY_VOICE);
        break;
    }
}

void movie_opening_scene_draw(void)
{
    rom_bank_select(BANK_CULLING);
    mat_push_unit();
    model_draw_address(MESH_OPENING_SCENE);
    mat_pop();
}

void movie_opening_presented_run(void)
{
    s32 fade;

    if (movie_cut_frame == 1)
        sound_play_music(BGM_OPENING);
    SHOW_TITLE(237, 0, 6, 60, 157)
}

void movie_opening_la_title_run(void)
{
    s32 fade;

    SHOW_TITLE(180, 6, 5, 80, 100)
}

void movie_opening_desert_title_run(void)
{
    s32 fade;

    SHOW_TITLE(180, 11, 4, 80, 100)
}

void movie_opening_intro1_run(void)
{
    movie_cut_play_hooks(CUT_OPENING_INTRO1, BANK_CULLING, 0.0f, movie_opening_intro_1_path,
        movie_opening_intro1_models, 0,
        movie_opening_intro_1_motion, movie_opening_scene_draw, movie_opening_intro1_hooks);
}

void movie_opening_intro2_run(void)
{
    movie_cut_play_hooks(CUT_OPENING_INTRO2, BANK_CULLING, 0.0f, movie_opening_intro_2_path,
        movie_opening_intro2_models, 0,
        movie_opening_intro_2_motion, movie_opening_scene_draw, movie_opening_intro2_hooks);
}

void movie_opening_flags_draw(void)
{
    Vec places[] = {
        { 42.5f, 363.0f, 1555.0f },
        { 17.5f, 348.0f, 1555.0f },
        { -7.5f, 343.0f, 1555.0f },
        { -32.5f, 348.0f, 1555.0f },
        { -57.5f, 363.0f, 1555.0f }
    };
    u32 i;

    mat_push_unit();
    model_draw(MODEL_FLAG_POLES);
    mat_pop();

    for (i = 0; i < 5; i++) {
        mat_push_unit();
        TRANSLATE(places[i]);
        switch (i) {
        case 0:
            DRAW_FLAG(movie_cut_frame / 3 + 5);
            break;
        case 1:
            DRAW_FLAG(movie_cut_frame / 3);
            break;
        case 2:
            DRAW_FLAG(movie_cut_frame / 3 + 7);
            break;
        case 3:
            DRAW_FLAG(movie_cut_frame / 3 + 2);
            break;
        case 4:
            DRAW_FLAG(movie_cut_frame / 3 + 15);
            break;
        }
        mat_pop();
    }

    movie_unfreeze_props();
}

void movie_opening_la2_scene_draw(void)
{
    Vec place;
    Vec speed;
    s32 i;

    movie_opening_flags_draw();
    place.x = 100.0f;
    place.y = 2115.0f;
    place.z = 1905.0f;
    speed.x = 0.0f;
    speed.y = 0.0f;
    speed.z = -0.1f;
    if (movie_cut_frame == 205) {
        for (i = 0; i < 8; i++)
            debris_create_smoking(&place, &speed, 16, 16, 80, 6.0f, 50.0f);
    }
}

void movie_opening_la4_scene_draw(void)
{
    Vec place = { -12.5f, 296.5f, 1414.5f };

    movie_opening_flags_draw();
    switch (movie_cut_frame) {
    case 170:
        CREATE_EFFECT(&place, FLIPBOOK_EXPLOSION_FLASH, 1.0f);
        break;
    case 171:
        CREATE_EFFECT(&place, FLIPBOOK_BIG_BLAST, 1.0f);
        break;
    }
}

void movie_opening_la5_scene_draw(void)
{
    Vec places[] = {
        { -46.0f, 53.0f, 1176.5f },
        { -14.0f, 53.0f, 1120.0f },
        { 33.5f, 53.0f, 1150.0f },
        { -27.0f, 53.0f, 1150.5f }
    };
    Vec speed = { 0.0f, 0.1f, 0.0f };
    s32 i;

    movie_opening_flags_draw();
    switch (movie_cut_frame) {
    case 1:
        for (i = 0; i < 4; i++)
            debris_create_smoking(&places[0], &speed, 8, 4, 30, 1.0f, 20.0f);
        break;
    case 45:
        for (i = 0; i < 4; i++)
            debris_create_smoking(&places[1], &speed, 6, 8, 16, 1.0f, 15.0f);
        break;
    case 95:
        for (i = 0; i < 4; i++)
            debris_create_smoking(&places[2], &speed, 7, 3, 40, 1.2f, 20.0f);
        break;
    case 145:
        for (i = 0; i < 4; i++)
            debris_create_smoking(&places[3], &speed, 8, 4, 30, 1.1f, 25.0f);
        break;
    }
}

void movie_opening_la1_run(void)
{
    Vec direction = { -0.6705017f, -0.670517f, -0.3114929f };

    SET_LIGHT(direction, 0.8789062f, 0.9179687f)
    movie_cut_play(CUT_OPENING_LA1, BANK_OPENING, 0.0f, movie_opening_la_1_path, movie_opening_la1_models, 0,
        movie_opening_la_1_motion, movie_opening_flags_draw);
}

void movie_opening_la2_run(void)
{
    Vec direction = { -0.7170104f, -0.4290771f, 0.5476379f };

    SET_LIGHT(direction, 0.9960937f, 0.5585937f)
    movie_cut_play(CUT_OPENING_LA2, BANK_OPENING, 0.0f, movie_opening_la_2_path, movie_opening_la2_models, 0,
        movie_opening_la_2_motion, movie_opening_la2_scene_draw);
}

void movie_opening_la3_run(void)
{
    Vec direction = { -0.5774841f, -0.5774841f, 0.5774841f };

    SET_LIGHT(direction, 0.734375f, 0.6445312f)
    movie_cut_play(CUT_OPENING_LA3, BANK_OPENING, 286.0f, movie_opening_la_3_path, movie_opening_la3_models,
        movie_opening_la3_shadows, movie_opening_la_3_motion, movie_opening_flags_draw);
}

void movie_opening_la4_run(void)
{
    Vec direction = { -0.592987f, -0.5649719f, 0.592987f };

    SET_LIGHT(direction, 0.9570312f, 0.9960937f)
    movie_cut_play_hooks(CUT_OPENING_LA4, BANK_OPENING, 0.0f, movie_opening_la_4_path, movie_opening_la4_models, 0,
        movie_opening_la_4_motion, movie_opening_la4_scene_draw, movie_opening_la4_hooks);
}

void movie_opening_la5_run(void)
{
    Vec direction = { -0.2616882f, -0.9495545f, 0.231781f };

    SET_LIGHT(direction, 0.9179687f, 0.9960937f)
    movie_cut_play_hooks(CUT_OPENING_LA5, BANK_OPENING, 53.1f, movie_opening_la_5_path, movie_opening_la5_models,
        movie_opening_la5_shadows, movie_opening_la_5_motion, movie_opening_la5_scene_draw, movie_opening_la5_hooks);
}

void movie_opening_desert1_run(void)
{
    Vec direction = { 0.2704467f, -0.8177794f, -0.5086975f };

    movie_cut_play(CUT_OPENING_DESERT1, BANK_OPENING, 0.5f, movie_opening_desert_1_path,
        movie_opening_desert1_models, 0,
        movie_opening_desert_1_motion, movie_opening_scene_draw);
    SET_LIGHT(direction, 0.6171875f, 0.703125f)
}

void movie_opening_desert2_run(void)
{
    Vec direction = { 0.2227152f, -0.6698803f, -0.6698803f };

    movie_cut_play(CUT_OPENING_DESERT2, BANK_OPENING, 0.5f, movie_opening_desert_2_path,
        movie_opening_desert2_models, 0,
        movie_opening_desert_2_motion, 0);
    SET_LIGHT(direction, 0.21875f, 0.359375f)
}

void movie_opening_desert3_run(void)
{
    Vec direction = { -0.4152832f, -0.8371582f, -0.3757324f };

    movie_cut_play_hooks(CUT_OPENING_DESERT3, BANK_OPENING, 0.5f, movie_opening_desert_3_path,
        movie_opening_desert3_models, 0,
        movie_opening_desert_3_motion, 0, movie_opening_desert3_hooks);
    SET_LIGHT(direction, 0.9960937f, 0.1015625f)
}

void movie_opening_desert4_run(void)
{
    Vec direction = { 0.2704467f, -0.8177794f, -0.5086975f };

    movie_cut_play_hooks(CUT_OPENING_DESERT4, BANK_OPENING, 0.5f, movie_opening_desert_4_path,
        movie_opening_desert4_models, 0,
        movie_opening_desert_4_motion, movie_opening_scene_draw, movie_opening_desert4_hooks);
    SET_LIGHT(direction, 0.6171875f, 0.703125f)
}

void movie_ending_scene_draw(void)
{
    mat_push_unit();
    model_draw_address(MESH_ENDING_SCENE);
    mat_pop();
}

void movie_ending1_run(void)
{
    Vec direction = { -0.3757324f, 0.6262207f, 0.6855468f };

    SET_LIGHT(direction, 0.9960937f, 0.3867187f)
    movie_cut_play_hooks(CUT_ENDING1, BANK_COLLISION, 0.5f, movie_ending_1_path, movie_ending1_models, 0,
        movie_ending_1_motion,
        movie_ending_scene_draw, movie_ending1_hooks);
}

void movie_ending2_run(void)
{
    Vec direction = { -0.3757324f, 0.6262207f, 0.6855468f };

    SET_LIGHT(direction, 0.9960937f, 0.3867187f)
    movie_cut_play_hooks(CUT_ENDING2, BANK_COLLISION, 0.5f, movie_ending_2_path, movie_ending2_models, 0,
        movie_ending_2_motion,
        movie_ending_scene_draw, movie_ending1_hooks);
}

void movie_ending3_run(void)
{
    Vec direction = { -0.3757324f, 0.6262207f, 0.6855468f };

    SET_LIGHT(direction, 0.9960937f, 0.3867187f)
    movie_cut_play_hooks(CUT_ENDING3, BANK_COLLISION, 0.5f, movie_ending_3_path, movie_ending3_models, 0,
        movie_ending_3_motion,
        movie_ending_scene_draw, movie_ending3_hooks);
}

void movie_ending4_run(void)
{
    Vec direction = { -0.3757324f, 0.6262207f, 0.6855468f };

    SET_LIGHT(direction, 0.9960937f, 0.3867187f)
    movie_cut_play_hooks(CUT_ENDING4, BANK_COLLISION, 0.5f, movie_ending_4_path, movie_ending4_models, 0,
        movie_ending_4_motion,
        movie_ending_scene_draw, movie_ending3_hooks);
}

void movie_ending5_run(void)
{
    Vec direction = { -0.3757324f, 0.6262207f, 0.6855468f };

    SET_LIGHT(direction, 0.9960937f, 0.3867187f)
    movie_cut_play_hooks(CUT_ENDING5, BANK_COLLISION, 0.5f, movie_ending_5_path, movie_ending5_models, 0,
        movie_ending_5_motion,
        movie_ending_scene_draw, movie_ending5_hooks);
}

void movie_ending6_run(void)
{
    f32 fade = 1.0f;
    Vec direction = { -0.3757324f, 0.6262207f, 0.6855468f };

    if (movie_cut_frame > 160)
        fade = (f32)(380.0 - (movie_cut_frame - 160.0)) / 380.0;
    NOT_NEGATIVE(fade)
    SET_LIGHT(direction, fade * 0.9960937, fade * 0.3867187)
    movie_cut_play_hooks(CUT_ENDING6, BANK_COLLISION, 0.5f, movie_ending_6_path, movie_ending6_models, 0,
        movie_ending_6_motion,
        movie_ending_scene_draw, movie_ending6_hooks);
    if (movie_cut_frame > 400)
        movie_next_cut();
}

void movie_end(void)
{
    camera.angle_x = 0.0f;
    camera.angle_y = 0.0f;
    camera.zoom = 1.0f;
    SET_WINDOW(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT)
    screen_display_on = movie_saved_play_enabled;
    SET_LIGHT(movie_light_direction, movie_light_strength, movie_light_ambient)
    plane_set_mode(0, 0, 1, -1);
    plane_set_mode(2, 0, 1, -1);
    game_flags = 0;
    stage_update_hook = movie_saved_stage_run;
}

void movie_run(void)
{
    Run step;

    movie_frame++;
    SET_LIGHT(movie_light_direction, movie_light_strength, movie_light_ambient)
    game_flags = movie_game_flags;
    step = *movie_cut;
    if (step)
        step();
    plane_scroll(0, 0, 0);
    plane_scroll(2, 0, 0);
    image_draw_part(64, 0, 0, 0, 64, 7, movie_frame_image);
    image_draw_part(64, 41, 0, 0, 64, 7, movie_frame_image);
    if (game_paused)
        movie_paused = 1;
    else
        movie_paused = 0;
    if (movie_paused) {
        movie_cut_frame--;
        movie_frame--;
    }

    if (!step
        || (pads[2].pressed & KEY_START1 && PLAYS(0))
        || (pads[2].pressed & KEY_START2 && PLAYS(1))
        || (player_count == 0 && active_player_count != 0)) {
        if (movie_last_active_players == active_player_count) {
            if (step)
                sound_stop_effects();
            movie_end();
            return;
        }
    }

    movie_last_active_players = active_player_count;
}

Run movie_la_start_cuts[3] = {
    movie_la_start1_run, movie_la_start2_run, 0,
};
Run movie_la_middle_cuts[2] = {
    movie_la_middle_run, 0,
};
Run movie_la_boss_cuts[2] = {
    movie_la_boss_run, 0,
};
Run movie_vegas_start_cuts[3] = {
    movie_vegas_start1_run, movie_vegas_start2_run, 0,
};
Run movie_alcatraz_start_cuts[3] = {
    movie_alcatraz_start1_run, movie_alcatraz_start2_run, 0,
};
Run movie_alcatraz_middle_cuts[2] = {
    movie_alcatraz_middle_run, 0,
};
Run movie_yosemite_start_cuts[2] = {
    movie_yosemite_start_run, 0,
};
Run movie_valley_start_cuts[3] = {
    movie_valley_start1_run, movie_valley_start2_run, 0,
};
Run movie_ending_cuts[9] = {
    movie_ending1_run, movie_ending2_run, movie_ending3_run, movie_ending4_run, movie_ending3_run,
    movie_ending4_run, movie_ending5_run, movie_ending6_run, 0,
};
Run movie_opening_cuts[15] = {
    movie_opening_presented_run, movie_opening_intro1_run, movie_opening_intro2_run,
    movie_opening_la_title_run, movie_opening_la1_run, movie_opening_la2_run, movie_opening_la4_run,
    movie_opening_la5_run, movie_opening_la3_run, movie_opening_desert_title_run, movie_opening_desert1_run,
    movie_opening_desert2_run, movie_opening_desert3_run, movie_opening_desert4_run, 0,
};
Run *movie_list[] = {
    movie_la_start_cuts, movie_la_middle_cuts, movie_la_boss_cuts, movie_vegas_start_cuts,
    movie_alcatraz_start_cuts, movie_alcatraz_middle_cuts, movie_yosemite_start_cuts,
    movie_valley_start_cuts, movie_ending_cuts, movie_opening_cuts,
};

void movie_start(s32 movie)
{
    if (movie != MOVIE_OPENING && player_count == 0)
        return;
    movie_last_active_players = active_player_count;
    movie_paused = 0;
    movie_frame = 0;
    movie_cut_frame = 0;
    movie_motion_time = 0.0f;
    movie_cut = movie_list[movie];
    camera.angle_x = 36.7f;
    camera.angle_y = 23.4f;
    SET_WINDOW(0, WINDOW_TOP, SCREEN_WIDTH, WINDOW_BOTTOM)
    movie_light_direction = light.direction;
    movie_light_strength = light.strength;
    movie_light_ambient = light.ambient;
    game_flags = ((game_flags | GAME_STOP_ALL) ^ GAME_STOP_EFFECTS) | (GAME_HIDE_ENEMIES | GAME_HIDE_PEOPLE);
    movie_game_flags = game_flags;
    game_flags |= GAME_END_SHOTS;
    rom_bank_select(BANK_SCROLL);
    if (movie == MOVIE_OPENING) {
        movie_title_image = image_load(picture_intro_captions);
        movie_frame_image = image_load(picture_screen_black);
        SET_WINDOW(0, 0, 0, 0)
        plane_set_mode(0, 0, 1, -1);
        plane_set_mode(2, 0, 1, -1);
    }

    if (movie == MOVIE_LA_START || movie == MOVIE_VEGAS_START || movie == MOVIE_ALCATRAZ_START ||
        movie == MOVIE_YOSEMITE_START || movie == MOVIE_VALLEY_START || movie == MOVIE_ENDING)
        movie_frame_image = image_load(picture_screen_black);
    if (movie != MOVIE_ENDING) {
        movie_saved_play_enabled = screen_display_on;
        screen_display_on = 0;
        movie_saved_stage_run = stage_update_hook;
        stage_update_hook = movie_run;
    }
}

void movie_ending_run(void)
{
    movie_frame++;
    if (*movie_cut)
        (*movie_cut)();
    if (game_paused)
        movie_paused = 1;
    else
        movie_paused = 0;
    if (movie_paused) {
        movie_cut_frame--;
        movie_frame--;
    }
}
