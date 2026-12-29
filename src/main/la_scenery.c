#include "translate.h"
#include "fast_sqrt.h"
#include "camera.h"
#include "vehicle.h"
#include "effect.h"
#include "heap.h"
#include "game.h"
#include "path.h"
#include "model.h"
#include "matrix.h"
#include "draw.h"
#include "screen.h"
#include "stage.h"
#include "rom/collision.h"
#include "rom/culling.h"
#include "rom/motion.h"
#include "vector.h"

typedef struct {
    Job job;
    s32 group;
    s32 index;
    const ShapeMap *maps[3];
    const MeshFace *meshes[3];
} StreetJob;

extern char la_block_states[];
extern char la_demo_block_states[];
extern f32 *la_ride_time;
extern s32 *la_path_number;
extern u16 la_not_playing;
extern u16 la_not_playing_copy;
extern s32 la_spare_state;
extern s32 la_inside_tower;
extern s32 la_north_hidden;
extern Vehicle **la_start_objects;
extern Vehicle **la_start_breakables;
extern Vehicle *la_start_containers;
extern Vehicle *la_start_trucks[2];
extern s32 la_start_object_count;
extern s32 la_screen_frame;
extern Vehicle *la_first_helicopter;
extern Vehicle *la_second_helicopter;
extern Vehicle *la_third_road_cars[];
extern Vehicle *la_parked_cars[];
extern Vehicle *la_second_road_cars[];
extern Vehicle *la_first_road_cars[];
extern Vehicle *la_all_cars[];
extern Scenery *la_bodies[];

extern void stage_title_job_create(s32 x, s32 y, s32 stage);
extern Job *text_job_create(s32 x, s32 y, char *text, s32 delay);
extern void post_create();

void la_create_parked_cars(void);
void la_remove_start_place(void);

enum { PATH_START, PATH_BACK, PATH_BOSS = 10 };

enum { BLOCKS = 24, ROADS = 46, DOORS = 4 };

/* Groups in the node list of the stage. */
enum {
    NODES_SIGN = 0x6291E,
    NODES_TOWER_BACK = 0x6299E,
    NODES_MIDDLE_BLOCK = 0x62A4A,
    NODES_SOUTH_BLOCK = 0x62AAA,
    NODES_TOWER = 0x62ED2,
    NODES_FREEWAY = 0x6556E,
    NODES_TOWER_FARTHEST = 0x656DC,
    NODES_MIDDLE_BLOCK_FAR = 0x6579C,
    NODES_SOUTH_BLOCK_FAR = 0x657E8,
    NODES_TOWER_FAR = 0x6593A
};

static __inline__ f32 view_limit(f32 distance)
{
    if (distance > 4000.0f)
        return -0.7f;
    if (distance > 3000.0f)
        return -0.5f;
    if (distance > 2000.0f)
        return -0.4f;
    return 0.0f;
}

#define DRAW_AT(x, y, z, model) \
    mat_push(); \
    mat_translate(x, y, z); \
    model_draw_address(model); \
    mat_pop()

#define DRAW(position, model) DRAW_AT((position).x, (position).y, (position).z, model)

const s32 la_start_launcher_count = 2;
const Place la_start_launcher_places[2] = {
    { { 407.0f, 3.0f, -2198.0f }, { 32767, 25486, 32768 } },
    { { 460.0f, 3.000002f, -2186.0f }, { -32768, -32768, 32768 } },
};
const s32 la_start_launcher_models[2] = { 5926, 5926 };

const s32 la_start_breakable_count = 6;
const Place la_start_breakable_places[6] = {
    { { 482.89993f, 3.0f, -2248.0f }, { -32767, -28216, 32768 } },
    { { 513.9f, 3.0f, -2297.3f }, { -32768, -30219, 32768 } },
    { { 455.0f, 3.0f, -2279.0f }, { 32767, 28216, 32768 } },
    { { 465.0f, 3.1f, -2333.0f }, { 32768, 29673, 32768 } },
    { { 400.0f, 3.0f, -2320.0f }, { -32768, -32768, 32768 } },
    { { 385.0f, 3.0f, -2263.0f }, { 32768, 32221, 32768 } },
};

const s32 la_start_explosive_count = 6;
const Place la_start_explosive_places[6] = {
    { { 213.0f, 8.0f, -2221.0f }, { -32767, -26196, 32768 } },
    { { 175.8f, 8.0f, -2336.0f }, { -32767, -19625, 32768 } },
    { { 207.20001f, 8.0f, -2308.5005f }, { 32767, 27306, 32768 } },
    { { 170.8f, 8.0f, -2221.0f }, { -32768, -29951, 32768 } },
    { { 381.8f, 8.0f, -2211.0f }, { -32767, -23665, 32768 } },
    { { 400.0f, 8.0f, -2237.0f }, { 32768, 30037, 32768 } },
};
const s32 la_spare_models[6] = {
    5740, 5737, 5736, 5735, 5734, 5738,
};

const s32 la_freeway_post_count = 39;
const Place la_freeway_post_places[39] = {
    { { -2475.0f, 209.99998f, -800.0f }, { 0, 32768, 0 } },
    { { -2305.0f, 209.99998f, -800.0f }, { 0, 0, 0 } },
    { { -2475.0f, 209.99998f, -1400.0f }, { 0, 32768, 0 } },
    { { -2305.0f, 209.99998f, -1400.0f }, { 0, 0, 0 } },
    { { -2305.0f, 209.99998f, -200.0f }, { 0, 0, 0 } },
    { { -2475.0f, 209.99998f, 400.0f }, { 0, 32768, 0 } },
    { { -2305.0f, 209.99998f, 400.0f }, { 0, 0, 0 } },
    { { -2475.0f, 209.99998f, -200.0f }, { 0, 32768, 0 } },
    { { -1617.5133f, 280.00003f, 1017.9048f }, { 0, 12754, 0 } },
    { { -1675.4865f, 280.00003f, 858.0952f }, { 0, -20013, 0 } },
    { { -1931.872f, 220.0f, 1199.6212f }, { 0, 9103, 0 } },
    { { -2041.128f, 220.0f, 1069.3788f }, { 0, -23664, 0 } },
    { { -1199.9999f, 320.0f, 785.0f }, { 0, -16383, 0 } },
    { { -200.0f, 320.0f, 955.0f }, { 0, 16384, 0 } },
    { { -200.0f, 320.0f, 785.0f }, { 0, -16383, 0 } },
    { { -700.0f, 320.0f, 955.0f }, { 0, 16384, 0 } },
    { { -700.0f, 320.0f, 785.0f }, { 0, -16383, 0 } },
    { { -1199.9999f, 320.0f, 955.0f }, { 0, 16384, 0 } },
    { { 300.0f, 320.0f, 955.0f }, { 0, 16384, 0 } },
    { { -2164.854f, 160.0f, 1477.4412f }, { 0, 5453, 0 } },
    { { 300.0f, 320.0f, 785.0f }, { 0, -16383, 0 } },
    { { 1400.0f, 320.0f, 955.0f }, { 0, 16384, 0 } },
    { { 1400.0f, 320.0f, 785.0f }, { 0, -16383, 0 } },
    { { 900.0001f, 320.0f, 955.0f }, { 0, 16384, 0 } },
    { { 900.0001f, 320.0f, 785.0f }, { 0, -16383, 0 } },
    { { -2475.0f, 209.99998f, -2000.0f }, { 0, 32768, 0 } },
    { { -2305.0f, 209.99998f, 2800.0f }, { 0, 0, 0 } },
    { { -2475.0f, 209.99998f, 2200.0f }, { 0, 32768, 0 } },
    { { -2305.0f, 209.99998f, 2200.0f }, { 0, 0, 0 } },
    { { -2475.0f, 209.99998f, 1600.0f }, { 0, 32768, 0 } },
    { { -2475.0f, 209.99998f, 2800.0f }, { 0, 32768, 0 } },
    { { -2305.0f, 209.99998f, -2000.0f }, { 0, 0, 0 } },
    { { -2475.0f, 209.99998f, 1000.0f }, { 0, 32768, 0 } },
    { { -2305.0f, 209.99998f, 1000.0f }, { 0, 0, 0 } },
    { { -2475.0f, 209.99998f, 3400.0f }, { 0, 32768, 0 } },
    { { -2305.0f, 209.99998f, 3400.0f }, { 0, 0, 0 } },
    { { -2305.0f, 209.99998f, 1600.0f }, { 0, 0, 0 } },
    { { -2475.0f, 209.99998f, -2600.0f }, { 0, 32768, 0 } },
    { { -2305.0f, 209.99998f, -2600.0f }, { 0, 0, 0 } },
};

const s32 la_spare_first_count = 36;
const Place la_spare_first_places[36] = {
    { { 1172.0f, 3.0f, -2015.0f }, { 0, 0, 0 } },
    { { 1172.0f, 3.0f, -1615.0f }, { 0, 0, 0 } },
    { { 1172.0f, 3.0f, -1215.0f }, { 0, 0, 0 } },
    { { 1172.0f, 3.0f, -705.0f }, { 0, 0, 0 } },
    { { 1172.0f, 3.0f, -305.0f }, { 0, 0, 0 } },
    { { 1172.0f, 3.0f, 95.0f }, { 0, 0, 0 } },
    { { 1172.0f, 3.0f, 495.0f }, { 0, 0, 0 } },
    { { 1172.0f, 3.0f, -2415.0f }, { 0, 0, 0 } },
    { { 1028.0f, 3.0f, -1595.0f }, { 0, -32767, 0 } },
    { { 1027.9993f, 3.0f, -1215.0f }, { 0, -32767, 0 } },
    { { 1027.9993f, 3.0f, -705.0f }, { 0, -32767, 0 } },
    { { 1027.9999f, 3.0f, -305.0f }, { 0, -32767, 0 } },
    { { 1027.9999f, 3.0f, 95.0f }, { 0, -32767, 0 } },
    { { 1027.9991f, 3.0f, 495.0f }, { 0, -32767, 0 } },
    { { -1028.998f, 3.0f, -2344.998f }, { 0, -32767, 0 } },
    { { -1029.0015f, 3.0f, -1914.9958f }, { 0, -32767, 0 } },
    { { -1029.0015f, 3.0f, -1294.9893f }, { 0, -32767, 0 } },
    { { -879.0f, 3.0f, -935.0f }, { 0, -32767, 0 } },
    { { -189.00012f, 3.0f, -934.9999f }, { 0, -32767, 0 } },
    { { -1230.998f, 3.0f, -2344.998f }, { 0, -32767, 0 } },
    { { -1231.0015f, 3.0f, -1914.9958f }, { 0, -32767, 0 } },
    { { -1231.0015f, 3.0f, -1294.9893f }, { 0, -32767, 0 } },
    { { -41.0f, 3.0f, -1294.9893f }, { 0, -32767, 0 } },
    { { 47.0f, 3.0f, -1294.9893f }, { 0, -32767, 0 } },
    { { 47.0f, 3.0f, -1914.9958f }, { 0, -32767, 0 } },
    { { 47.0f, 3.0f, -2344.998f }, { 0, -32767, 0 } },
    { { -41.0f, 3.0f, -1914.9958f }, { 0, -32767, 0 } },
    { { -41.0f, 3.0f, -2344.998f }, { 0, -32767, 0 } },
    { { 1173.0f, 3.1f, -2714.9958f }, { 0, -32767, 0 } },
    { { 1173.0f, 3.1f, -3294.998f }, { 0, -32767, 0 } },
    { { 1028.0f, 3.0f, -3294.998f }, { 0, -32767, 0 } },
    { { 1028.0f, 3.0f, -2714.9958f }, { 0, -32767, 0 } },
    { { -1565.998f, 3.0f, -2489.998f }, { 0, -32767, 0 } },
    { { -2138.998f, 3.0f, -2489.998f }, { 0, -32767, 0 } },
    { { -1565.998f, 3.0f, -2630.998f }, { 0, -32767, 0 } },
    { { -1952.998f, 3.0f, -2630.998f }, { 0, -32767, 0 } },
};

const s32 la_spare_second_count = 34;
const Place la_spare_second_places[34] = {
    { { 1172.0f, 3.0f, -1815.0f }, { 0, 0, 0 } },
    { { 1172.0f, 3.0f, -1415.0f }, { 0, 0, 0 } },
    { { 1172.0f, 3.0f, -1015.0f }, { 0, 0, 0 } },
    { { 1172.0f, 3.0f, -505.0f }, { 0, 0, 0 } },
    { { 1172.0f, 3.0f, -105.0f }, { 0, 0, 0 } },
    { { 1172.0f, 3.0f, 295.0f }, { 0, 0, 0 } },
    { { 1172.0f, 3.0f, 695.0f }, { 0, 0, 0 } },
    { { 1172.0f, 3.0f, -2215.0f }, { 0, 0, 0 } },
    { { 1028.0f, 3.0f, -1415.0f }, { 0, -32767, 0 } },
    { { 1028.0f, 3.0f, -1014.9997f }, { 0, -32767, 0 } },
    { { 1027.9999f, 3.0f, -505.0f }, { 0, -32767, 0 } },
    { { 1027.9999f, 3.0f, -105.0f }, { 0, -32767, 0 } },
    { { 1027.9999f, 3.0f, 295.0f }, { 0, -32767, 0 } },
    { { 1027.9991f, 3.0f, 695.0f }, { 0, -32767, 0 } },
    { { -1028.999f, 3.0f, -2144.999f }, { 0, -32767, 0 } },
    { { -1028.998f, 3.0f, -1504.9999f }, { 0, -32767, 0 } },
    { { -1029.002f, 3.0f, -1084.996f }, { 0, -32767, 0 } },
    { { -659.0001f, 3.0f, -935.0f }, { 0, -32767, 0 } },
    { { -1230.999f, 3.0f, -2144.999f }, { 0, -32767, 0 } },
    { { -1230.998f, 3.0f, -1504.9999f }, { 0, -32767, 0 } },
    { { -1231.002f, 3.0f, -1084.996f }, { 0, -32767, 0 } },
    { { -41.0f, 3.0f, -1084.996f }, { 0, -32767, 0 } },
    { { -41.0f, 3.0f, -1504.9999f }, { 0, -32767, 0 } },
    { { 47.0f, 3.0f, -1504.9999f }, { 0, -32767, 0 } },
    { { 47.0f, 3.0f, -1084.996f }, { 0, -32767, 0 } },
    { { 47.0f, 3.0f, -2144.999f }, { 0, -32767, 0 } },
    { { -41.0f, 3.0f, -2144.999f }, { 0, -32767, 0 } },
    { { 1173.0f, 3.1f, -2994.999f }, { 0, -32767, 0 } },
    { { 1028.0f, 3.0f, -2994.999f }, { 0, -32767, 0 } },
    { { -1382.999f, 3.0f, -2489.999f }, { 0, -32767, 0 } },
    { { -1955.999f, 3.0f, -2489.999f }, { 0, -32767, 0 } },
    { { -1382.999f, 3.0f, -2630.999f }, { 0, -32767, 0 } },
    { { -1769.999f, 3.0f, -2630.999f }, { 0, -32767, 0 } },
    { { -2136.999f, 3.0f, -2630.999f }, { 0, -32767, 0 } },
};

const s32 la_first_street_count = 108;
const Place la_first_street_places[108] = {
#include "assets/0010023C.inc"
};

const s32 la_second_street_count = 108;
const Place la_second_street_places[108] = {
#include "assets/00100C60.inc"
};

const s32 la_third_street_count = 108;
const Place la_third_street_places[108] = {
#include "assets/00101684.inc"
};

const s32 la_wreck_count = 17;
const Place la_wreck_places[17] = {
    { { -1072.0f, -0.5f, -865.0f }, { 0, -26942, 0 } },
    { { -1099.2343f, 0.0f, -1108.7053f }, { 0, -16992, 0 } },
    { { -1162.0215f, 0.0f, -974.5991f }, { 32768, -31464, 32768 } },
    { { -1082.6477f, 0.0f, -970.5243f }, { 0, -32562, 0 } },
    { { -1156.0f, 0.0f, -493.0f }, { 32768, 32767, -32768 } },
    { { -1058.0f, 0.0f, -480.0f }, { 0, -20024, 0 } },
    { { -1186.0f, 12.0f, -460.0f }, { 16384, 25486, 0 } },
    { { -1090.6843f, 0.0f, -1037.325f }, { 0, -20024, 0 } },
    { { -1202.0f, 0.0f, 884.0f }, { -32767, 27670, 32768 } },
    { { -1151.0f, 0.0f, 928.0f }, { 0, 19660, 0 } },
    { { -1158.8876f, -0.5f, -670.3403f }, { 0, 22573, 0 } },
    { { -1054.0f, -0.5f, -703.0f }, { -32767, -18568, -32768 } },
    { { 1064.5f, -0.5f, -435.0f }, { -32768, -28894, -32768 } },
    { { 1135.0f, -0.5f, 380.0f }, { 0, 20024, 0 } },
    { { 1138.0f, -0.5f, -1510.0f }, { 32767, 25105, -32768 } },
    { { -1147.5355f, 0.0f, -1037.6608f }, { -32767, -20390, -32768 } },
    { { -1238.0143f, -0.5f, -893.3601f }, { 32767, 26624, -32768 } },
};
const s32 la_wreck_models[17] = {
    19, 5, 4, 3, 1, 2, 6, 5, 4, 3, 8, 18, 18, 8, 18, 5, 18,
};

const s32 la_street_post_count = 32;
const Place la_street_post_places[32] = {
    { { -1225.0f, 3.0f, -2300.0f }, { 0, 32768, 0 } },
    { { -1225.0f, 3.0f, -2000.0f }, { 0, 32768, 0 } },
    { { -1225.0f, 3.0f, -1450.0f }, { 0, 32768, 0 } },
    { { -1225.0f, 3.0f, -1150.0f }, { 0, 32768, 0 } },
    { { -1035.0f, 3.0f, -2300.0f }, { 0, 0, 0 } },
    { { -1035.0f, 3.0f, -2000.0f }, { 0, 0, 0 } },
    { { -1035.0f, 3.0f, -1450.0f }, { 0, 0, 0 } },
    { { -1035.0f, 3.0f, -1150.0f }, { 0, 0, 0 } },
    { { 1165.0f, 3.0f, 600.0f }, { 0, 0, 0 } },
    { { 1035.0f, 3.0f, 400.0f }, { 0, 32768, 0 } },
    { { 1165.0f, 3.0f, 200.0f }, { 0, 0, 0 } },
    { { 1035.0f, 3.0f, 0.000004f }, { 0, 32768, 0 } },
    { { 1165.0f, 3.0f, -200.0f }, { 0, 0, 0 } },
    { { 1035.0f, 3.0f, -1100.0f }, { 0, 32768, 0 } },
    { { 1165.0f, 3.0f, -1350.0f }, { 0, 0, 0 } },
    { { 1165.0f, 3.0f, -1750.0f }, { 0, 0, 0 } },
    { { 1035.0f, 3.0f, -1550.0f }, { 0, 32768, 0 } },
    { { 1035.0f, 3.0f, -2850.0f }, { 0, 32768, 0 } },
    { { 1165.0f, 3.0f, -2150.0f }, { 0, 0, 0 } },
    { { 1165.0f, 3.0f, -600.0f }, { 0, 0, 0 } },
    { { 1035.0f, 3.0f, -400.0f }, { 0, 32768, 0 } },
    { { -1450.0f, 3.0f, -2495.0f }, { 0, 16384, 0 } },
    { { -2000.0f, 3.0f, -2495.0f }, { 0, 16384, 0 } },
    { { -1700.0f, 3.0f, -2625.0f }, { 0, -16383, 0 } },
    { { 800.0f, 3.0f, -2625.0f }, { 0, -16383, 0 } },
    { { 300.0f, 3.0f, -2625.0f }, { 0, -16383, 0 } },
    { { -300.0f, 3.0f, -2625.0f }, { 0, -16383, 0 } },
    { { -800.0f, 3.0f, -2625.0f }, { 0, -16383, 0 } },
    { { -800.0f, 3.0f, -925.0f }, { 0, -16383, 0 } },
    { { -500.0f, 3.0f, -925.0f }, { 0, -16383, 0 } },
    { { -800.0f, 3.0f, -795.0f }, { 0, 16384, 0 } },
    { { -500.0f, 3.0f, -795.0f }, { 0, 16384, 0 } },
};

const s32 la_parked_count = 22;
const Place la_parked_places[22] = {
    { { -934.72876f, 0.0f, -839.3047f }, { 0, -26961, 0 } },
    { { -1303.5022f, 0.0f, -858.28076f }, { 0, 29127, 0 } },
    { { -1211.0f, 0.0f, -1173.0f }, { 0, 16384, 0 } },
    { { -1049.0f, 0.0f, -1081.0f }, { 0, -16384, 0 } },
    { { -1049.0f, 0.0f, -301.0f }, { 0, -16384, 0 } },
    { { -1175.0f, 0.0f, -123.0f }, { 0, 19296, 0 } },
    { { -1211.0f, 0.0f, 252.0f }, { 0, 16384, 0 } },
    { { -785.0f, 0.0f, 951.0f }, { 0, 32767, 0 } },
    { { -930.0f, 0.0f, 789.0f }, { 32768, 32768, -32768 } },
    { { -1197.0f, 0.0f, 359.0f }, { 0, 22937, 0 } },
    { { -1055.0f, 0.0f, 591.0f }, { -32767, -18204, -32768 } },
    { { -1061.0f, 0.0f, 175.0f }, { -32767, -20024, -32768 } },
    { { 1050.0f, 0.0f, 575.0f }, { 32767, 16384, -32768 } },
    { { 1050.0f, 1.552132f, 113.43777f }, { 0, 21119, -1355 } },
    { { 1127.0575f, 0.0f, -172.99208f }, { 32767, 27409, -32768 } },
    { { 1136.1676f, 0.0f, -220.66934f }, { 0, -22245, 0 } },
    { { 1080.2389f, 0.0f, -776.5282f }, { 32767, 20264, -32768 } },
    { { 1066.454f, 0.0f, -1111.2874f }, { 0, 19296, 0 } },
    { { 1159.8f, 1.850806f, -1293.7288f }, { 0, -20910, 938 } },
    { { 1050.0f, 0.0f, -1342.7896f }, { 32767, 16384, -32768 } },
    { { 1033.2921f, 0.0f, -1706.3894f }, { 0, -27043, 0 } },
    { { 1072.4796f, 0.0f, -2213.192f }, { 0, 21117, 0 } },
};
const s32 la_parked_models[22] = {
    9, 10, 11, 12, 13, 14, 9, 10,
    11, 12, 13, 14, 9, 10, 11, 12,
    13, 14, 9, 10, 11, 12,
};

const s32 la_body_count = 3;
const Place la_body_places[3] = {
    { { -1097.7433f, 1.573416f, -960.7439f }, { -32768, -29979, 32768 } },
    { { -1159.5347f, 2.434134f, -954.74994f }, { 0, -16944, 0 } },
    { { -1201.0975f, 0.93887f, -913.9639f }, { -32767, -18359, 32768 } },
};
const s32 la_body_models[3] = { 4337, 4339, 4340 };

const Vec la_near_tower_place = { 0.0f, 153.0f, 2200.0f };
const Vec la_tower_place = { 0.0f, 153.0f, 2200.0f };
const Vec la_spare_tower_places[5] = {
    { 240.0f, 693.0f, 2000.0f },
    { -240.0f, 693.0f, 2000.0f },
    { -240.0f, 693.0f, 2400.0f },
    { 240.0f, 693.0f, 2400.0f },
    { 0.0f, 2643.0f, 2190.0f },
};
const Vec la_tower_back_place = { 0.0f, 708.0f, 2850.0f };
const Vec la_sign_place = { -1750.0f, 663.0f, 2200.0f };
const Vec la_tower_front_place = { 0.0f, 423.0f, 1720.0f };
const Vec la_spare_front_places[2] = {
    { 0.0f, 245.0f, 1620.0f },
    { 0.0f, 75.0f, 1500.0f },
};

const s32 la_screen_models[61] = {
    1259, 1260, 1261, 1262, 1263, 1264, 1265, 1266,
    1267, 1268, 1269, 1270, 1271, 1272, 1273, 1274,
    1275, 1276, 1277, 1278, 1279, 1280, 1281, 1282,
    1283, 1284, 1285, 1286, 1287, 1288, 1289, 1290,
    1291, 1292, 1293, 1294, 1295, 1296, 1297, 1298,
    1299, 1300, 1301, 1302, 1303, 1304, 1305, 1306,
    1307, 1308, 1309, 1310, 1311, 1312, 1313, 1314,
    1315, 1316, 1317, 1318, 0,
};
const Vec la_screen_place = { 0.0f, 57.0f, 2200.0f };

void la_draw_screen(void)
{
    if (view_has_point_xz_or_near(&la_screen_place, -0.35f, 1500.0f)) {
        if (la_screen_models[la_screen_frame] == 0)
            la_screen_frame = 0;
        mat_push();
        TRANSLATE(la_screen_place);
        model_draw(la_screen_models[la_screen_frame]);
        mat_pop();
        if (!(game_flags & GAME_STOP_VEHICLES))
            la_screen_frame++;
    }
}

const Vec la_south_block_place = { 535.0f, 3.0f, -2265.0f };

void la_draw_south_block(void)
{
    f32 x, z;

    switch (*la_path_number) {
    case PATH_START:
        if (*la_ride_time >= 800.0f)
            la_north_hidden = 1;
        break;
    case PATH_BACK:
        if (*la_ride_time >= 750.0f)
            la_north_hidden = 0;
        break;
    }

    x = camera.position.x - la_south_block_place.x;
    z = camera.position.z - la_south_block_place.z;
    x = x * x + z * z;
    if (view_has_point_xz_or_near(&la_south_block_place, -0.3f, 800.0f)) {
        DRAW_AT(535.0f, 3.0f, -2265.0f, x < SQUARE(1200.0f) ? NODES_SOUTH_BLOCK : NODES_SOUTH_BLOCK_FAR);
    }
}

void la_draw_freeway(void)
{
    DRAW_AT(0.0f, 0.0f, 0.0f, NODES_FREEWAY);
}

const Vec la_middle_block_place = { -499.0f, 0.0f, 0.0f };

void la_draw_middle_block(void)
{
    f32 x, z;

    if (*la_path_number == PATH_START && (la_north_hidden || la_inside_tower))
        return;
    x = camera.position.x - la_middle_block_place.x;
    z = camera.position.z - la_middle_block_place.z;
    x = x * x + z * z;
    if (view_has_point_xz(&la_middle_block_place, -0.1f) || x < SQUARE(1200.0f)) {
        mat_push();
        TRANSLATE(la_middle_block_place);
        if (!(*la_ride_time >= 900.0f && *la_ride_time <= 1200.0f && *la_path_number != PATH_BOSS) &&
            x < SQUARE(2000.0f))
            model_draw_address(NODES_MIDDLE_BLOCK);
        else
            model_draw_address(NODES_MIDDLE_BLOCK_FAR);
        mat_pop();
    }
}

void la_draw_tower_back(void)
{
    DRAW(la_tower_back_place, NODES_TOWER_BACK);
}

void la_draw_tower(void)
{
    DRAW(la_near_tower_place, NODES_TOWER);
    la_draw_screen();
}

void la_draw_far_tower(void)
{
    f32 x, z;

    if (*la_path_number == PATH_START) {
        if (*la_ride_time >= 980.0f && *la_ride_time < 1250.0f)
            return;
        if (*la_ride_time >= 2760.0f && *la_ride_time < 3100.0f)
            return;
    }
    mat_push();
    TRANSLATE(la_tower_place);
    x = camera.position.x - la_tower_place.x;
    z = camera.position.z - la_tower_place.z;
    model_draw_address(x * x + z * z < SQUARE(3000.0f) ? NODES_TOWER_FAR : NODES_TOWER_FARTHEST);
    mat_pop();
    la_draw_screen();
}

s32 la_sign_in_view(void)
{
    if (la_north_hidden || !view_has_point_xz_or_near(&la_sign_place, -0.3f, 1200.0f))
        return 0;
    if (*la_path_number == PATH_START) {
        if (*la_ride_time >= 950.0f && *la_ride_time < 1150.0f)
            return 0;
        if (*la_ride_time >= 1700.0f && *la_ride_time < 1950.0f)
            return 0;
        if (*la_ride_time >= 2850.0f && *la_ride_time < 3430.0f)
            return 0;
    }
    return 1;
}

const Vec la_spare_screen_place = { 0.0f, 4.0f, 2200.0f };

s32 la_is_near_tower_front(void)
{
    f32 x, z;

    if (camera.position.z > la_tower_front_place.z)
        return 0;
    x = camera.position.x - la_tower_front_place.x;
    z = camera.position.z - la_tower_front_place.z;
    if (x * x + z * z > SQUARE(2500.0f))
        return 0;
    return 1;
}

void la_draw_background(void)
{
    DRAW_AT(0.0f, 0.0f, 0.0f, NODES_LA_BACKGROUND);
}

const Vec la_block_places[24] = {
    { -2390.0f, 0.0f, 3130.0f },
    { -1130.0f, 0.0f, 3130.0f },
    { -450.0f, 0.0f, 3130.0f },
    { 200.0f, 0.0f, 3130.0f },
    { 1100.0f, 0.0f, 3130.0f },
    { -2390.0f, 0.0f, 2000.0f },
    { -2390.0f, 0.0f, -10.0f },
    { -2390.0f, 0.0f, -1285.0f },
    { -2390.0f, 0.0f, -2135.0f },
    { 1100.0f, 0.0f, 2000.0f },
    { 1100.0f, 0.0f, 0.0f },
    { 1100.0f, 0.0f, -1710.0f },
    { -2390.0f, 0.0f, -2560.0f },
    { -1760.0f, 0.0f, -2560.0f },
    { -535.0f, 0.0f, -2560.0f },
    { 535.0f, 0.0f, -2560.0f },
    { 1100.0f, 0.0f, -2560.0f },
    { -1755.0f, 0.0f, -1710.0f },
    { 0.0f, 0.0f, -1700.0f },
    { 535.0f, 0.0f, -1300.0f },
    { -1760.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { -1760.0f, 0.0f, 2350.0f },
    { 0.0f, 0.0f, 2200.0f },
};

const s32 la_block_near_models[24] = {
    0x62FE2, 0x6315E, 0x6331C, 0x63528, 0x636DE, 0x63832, 0x639B0, 0x63B5A,
    0x63C54, 0x63F46, 0x64140, 0x642A2, 0x64452, 0x645C4, 0x6470A, 0x647B6,
    0x648E8, 0x64A48, 0x64CB6, 0x64D88, 0x65040, 0x65228, 0x6533A, 0x62BFC,
};

const s32 la_block_far_models[24] = {
    0x65A30, 0x65B38, 0x65CB8, 0x63528, 0x65F94, 0x6609A, 0x661AC, 0x66286,
    0x6633A, 0x66534, 0x6669E, 0x66786, 0x6688A, 0x6697E, 0x66A5E, 0x66AE0,
    0x66BA0, 0x66CA4, 0x66E06, 0x66EA2, 0x6708E, 0x671CC, 0x6727E, 0x67360,
};

const f32 la_block_near_limits[24] = {
    1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f,
    1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f,
    1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f, 2000.0f, 2000.0f,
};

void la_draw_city_blocks(void)
{
    s32 i;
    f32 x, z, distance, way_x, way_z, limit;

    for (i = 0; i < BLOCKS; i++) {
        la_block_states[i] = '0';

        if (*la_path_number == PATH_START && *la_ride_time >= 0.0f && *la_ride_time < 200.0f) {
            if (i == 0 || i == 4 || i == 5 || i == 6 || i == 7 || i == 8 || i == 15 || i == 16)
                continue;
        }
        if (la_inside_tower) {
            if ((i >= 12 && i <= 16) || (i >= 7 && i <= 8) || i == 10 || i == 21 || (i >= 17 && i <= 19))
                continue;
        }
        if (la_north_hidden) {
            if (i == 0 || i == 4 || i == 5 || i == 6 || i == 22 || i == 23)
                continue;
        }

        x = camera.position.x - la_block_places[i].x;
        z = camera.position.z - la_block_places[i].z;
        distance = FAST_SQRT(x * x + z * z);
        if (distance > 1e-6f) {
            way_x = x / distance;
            way_z = z / distance;
        } else {
            way_x = way_z = 0.0f;
        }
        limit = view_limit(distance);
        if (way_x * camera_direction.x + way_z * camera_direction.z < limit ||
            distance < la_block_near_limits[i]) {
            mat_push();
            TRANSLATE(la_block_places[i]);
            if (distance > 2200.0f) {
                model_draw_address(la_block_far_models[i]);
                la_block_states[i] = '2';
            } else {
                model_draw_address(la_block_near_models[i]);
                la_block_states[i] = '1';
            }
            mat_pop();
        }
    }

    la_draw_freeway();
    la_draw_south_block();
    la_draw_middle_block();
}

void la_ground_draw(Vehicle *ground)
{
    f32 x, z, distance;

    la_draw_background();
    la_draw_city_blocks();

    x = camera.position.x - la_tower_place.x;
    z = camera.position.z - la_tower_place.z;
    distance = x * x + z * z;
    if (distance < 640000.0 || z > -600.0f) {
        if (la_tower_place.z - 400.0f < camera.position.z) {
            la_draw_tower_back();
            la_draw_tower();
            if (ABS(x) < 300.0 && *la_path_number != PATH_BOSS) {
                la_inside_tower = 1;
                return;
            }
        } else {
            la_draw_tower();
        }
    } else if (distance < SQUARE(1200.0f) || view_has_point_xz(&la_tower_place, -0.3f)) {
        if (*la_path_number == PATH_BACK && *la_ride_time >= 1260.0f && *la_ride_time < 1470.0f)
            la_draw_tower();
        else
            la_draw_far_tower();
    }
    la_inside_tower = 0;
}

void la_ground_stop(Vehicle *ground)
{
    la_remove_start_place();
}

const Vec la_demo_block_places[24] = {
    { -2390.0f, 0.0f, 3130.0f },
    { -1130.0f, 0.0f, 3130.0f },
    { -450.0f, 0.0f, 3130.0f },
    { 200.0f, 0.0f, 3130.0f },
    { 1100.0f, 0.0f, 3130.0f },
    { -2390.0f, 0.0f, 2000.0f },
    { -2390.0f, 0.0f, -10.0f },
    { -2390.0f, 0.0f, -1285.0f },
    { -2390.0f, 0.0f, -2135.0f },
    { 1100.0f, 0.0f, 2000.0f },
    { 1100.0f, 0.0f, 0.0f },
    { 1100.0f, 0.0f, -1710.0f },
    { -2390.0f, 0.0f, -2560.0f },
    { -1760.0f, 0.0f, -2560.0f },
    { -535.0f, 0.0f, -2560.0f },
    { 535.0f, 0.0f, -2560.0f },
    { 1100.0f, 0.0f, -2560.0f },
    { -1755.0f, 0.0f, -1710.0f },
    { 0.0f, 0.0f, -1700.0f },
    { 535.0f, 0.0f, -1300.0f },
    { -1760.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    { -1760.0f, 0.0f, 2350.0f },
    { 0.0f, 0.0f, 2200.0f },
};

const s32 la_demo_block_near_models[24] = {
    0x62FE2, 0x6315E, 0x6331C, 0x63528, 0x636DE, 0x63832, 0x639B0, 0x63B5A,
    0x63C54, 0x63F46, 0x64140, 0x642A2, 0x64452, 0x645C4, 0x6470A, 0x647B6,
    0x648E8, 0x64A48, 0x64CB6, 0x64D88, 0x65040, 0x65228, 0x6533A, 0x62BFC,
};

const s32 la_demo_block_far_models[24] = {
    0x65A30, 0x65B38, 0x6331C, 0x65E3A, 0x65F94, 0x6609A, 0x661AC, 0x66286,
    0x6633A, 0x66534, 0x6669E, 0x66786, 0x6688A, 0x6697E, 0x66A5E, 0x66AE0,
    0x66BA0, 0x66CA4, 0x66E06, 0x66EA2, 0x6708E, 0x671CC, 0x6727E, 0x67360,
};

const f32 la_demo_block_near_limits[24] = {
    1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f,
    1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f,
    1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f, 1500.0f, 2000.0f, 2000.0f,
};

const Vec la_demo_south_block_place = { 535.0f, 3.0f, -2265.0f };
const Vec la_demo_middle_block_place = { -499.0f, 0.0f, 0.0f };

void la_draw_demo_city(s32 hide_tower)
{
    s32 i;
    f32 x, z, distance, way_x, way_z, limit;

    la_draw_background();
    for (i = 0; i < BLOCKS; i++) {
        x = camera.position.x - la_demo_block_places[i].x;
        z = camera.position.z - la_demo_block_places[i].z;
        distance = FAST_SQRT(x * x + z * z);
        if (distance > 1e-6f) {
            way_x = x / distance;
            way_z = z / distance;
        } else {
            way_x = way_z = 0.0f;
        }
        limit = view_limit(distance);
        if (way_x * camera_direction.x + way_z * camera_direction.z < limit ||
            distance < la_demo_block_near_limits[i]) {
            mat_push();
            TRANSLATE(la_demo_block_places[i]);
            if (distance > 1200.0f) {
                model_draw_address(la_demo_block_far_models[i]);
                la_demo_block_states[i] = '2';
            } else {
                model_draw_address(la_demo_block_near_models[i]);
                la_demo_block_states[i] = '1';
            }
            mat_pop();
        }
    }

    la_draw_freeway();
    if (view_has_point_xz_or_near(&la_demo_south_block_place, -0.3f, 800.0f)) {
        DRAW_AT(535.0f, 3.0f, -2265.0f, x < SQUARE(1200.0f) ? NODES_SOUTH_BLOCK : NODES_SOUTH_BLOCK_FAR);
    }
    if (view_has_point_xz_or_near(&la_demo_middle_block_place, -0.1f, 1200.0f)) {
        DRAW(la_demo_middle_block_place, NODES_MIDDLE_BLOCK);
    }

    if (!hide_tower) {
        x = camera.position.x - la_tower_place.x;
        z = camera.position.z - la_tower_place.z;
        distance = x * x + z * z;
        if (distance < 640000.0 || z > -500.0f) {
            if (la_tower_place.z - 300.0f < camera.position.z)
                la_draw_tower_back();
        } else if (!(distance < SQUARE(1200.0f)) && !view_has_point_xz(&la_tower_place, -0.35f)) {
            return;
        }
        la_draw_tower();
    }
}

const s32 la_door_models[4] = { 6320, 6321, 6322, 6323 };

const ShapeMap *la_start_launcher_maps[2] = { la_launcher_map, la_launcher_map };
const MeshFace *la_start_launcher_meshes[2] = { la_launcher_mesh, la_launcher_mesh };
const MotionData *la_door_motions[4] = { la_door_motion_0, la_door_motion_1, la_door_motion_2, la_door_motion_3 };
const ShapeMap *la_door_maps[4] = {
    helicopter_hatch_0_map, helicopter_hatch_1_map, helicopter_hatch_2_map, helicopter_hatch_3_map
};
const MeshFace *la_door_meshes[4] = {
    helicopter_hatch_0_mesh, helicopter_hatch_1_mesh, helicopter_hatch_2_mesh, helicopter_hatch_3_mesh
};

Vehicle *la_helicopter_create(s32 (*check)(void), void (*stop)(Vehicle *), f32 speed, const MotionData *motion)
{
    Vehicle *helicopter;
    s32 i;

    helicopter = vehicle_create(VEHICLE_HELICOPTER, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    helicopter->stop = stop;
    helicopter_setup(helicopter, motion, 0.0f, speed, 2379, 6349, 6350,
        helicopter_body_map, helicopter_body_mesh, helicopter_rotor_map, helicopter_rotor_mesh,
        helicopter_tail_rotor_map, helicopter_tail_rotor_mesh);
    for (i = 0; i < DOORS; i++)
        hatch_init(vehicle_create(VEHICLE_HATCH, 0.0f, 0.0f, 0.0f, 0, 0, 0), helicopter, check,
            la_door_models[i], la_door_motions[i], la_door_maps[i], la_door_meshes[i]);
    return helicopter;
}

void la_first_helicopter_stop(Vehicle *object)
{
    la_first_helicopter = 0;
}

void la_second_helicopter_stop(Vehicle *object)
{
    la_second_helicopter = 0;
}

s32 la_helicopter_keep_flying(void)
{
    return 0;
}

const MotionData *la_first_helicopter_motion = la_first_helicopter_motion_0;
const MotionData *la_second_helicopter_motion = la_second_helicopter_motion_0;

Vehicle **la_create_helicopter(s32 (*check)(void), f32 speed, s32 number)
{
    switch (number) {
    case 0:
        la_first_helicopter = la_helicopter_create(check, la_first_helicopter_stop, speed,
            la_first_helicopter_motion);
        return &la_first_helicopter;
    case 1:
        la_second_helicopter = la_helicopter_create(check, la_second_helicopter_stop, speed,
            la_second_helicopter_motion);
        helicopter_set_end_check(la_second_helicopter, la_helicopter_keep_flying);
        helicopter_set_wreck(la_second_helicopter, 2381, helicopter_wreck_map, helicopter_wreck_mesh);
        return &la_second_helicopter;
    }
    return 0;
}

const s32 la_road_times[46] = {
    3600, 3600, 3600, 3600, 3600, 3600, 3600, 3600,
    3600, 3600, 3600, 3600, 3600, 3600, 3000, 3000,
    3000, 3000, 3000, 3000, 3000, 3000, 3000, 3000,
    3000, 3000, 3000, 3000, 3000, 3000, 2100, 2100,
    2100, 2100, 1500, 1500, 1500, 1500, 2000, 2000,
    2000, 2000, 1950, 1950, 1950, 1950,
};

const s32 la_road_car_counts[46] = {
    13, 15, 14, 15, 13, 14, 13, 15,
    12, 13, 9, 8, 10, 10, 10, 9,
    10, 10, 10, 8, 11, 11, 10, 10,
    9, 10, 9, 8, 9, 8, 10, 9,
    10, 9, 8, 9, 9, 8, 10, 10,
    9, 11, 8, 8, 9, 8,
};

const CarModels la_car_models[9] = {
    { 1177, 1171, 1174, 1181, 1183, 1180, 0, 0 },
    { 1178, 1172, 1175, 1181, 1183, 1180, 0, 0 },
    { 1179, 1173, 1176, 1181, 1183, 1180, 0, 0 },
    { 5132, 5126, 5129, 5136, 5138, 5135, 0, 0 },
    { 5133, 5127, 5130, 5136, 5138, 5135, 0, 0 },
    { 5134, 5128, 5131, 5136, 5138, 5135, 0, 0 },
    { 1118, 1112, 1115, 1122, 1124, 1121, 1, 0 },
    { 1119, 1113, 1116, 1122, 1124, 1121, 1, 0 },
    { 1120, 1114, 1117, 1122, 1124, 1121, 1, 0 },
};

const Vec la_car_front_places[10] = {
    { 14.5f, 2.3f, 0.0f },
    { 14.5f, 2.3f, 0.0f },
    { 14.5f, 2.3f, 0.0f },
    { 14.4f, 2.3f, 0.0f },
    { 14.4f, 2.3f, 0.0f },
    { 14.4f, 2.3f, 0.0f },
    { 25.0f, 3.7f, 0.0f },
    { 25.0f, 3.7f, 0.0f },
    { 25.0f, 3.7f, 0.0f },
    { 8.82f, 0.0f, 0.0f },
};

const Vec la_car_rear_places[10] = {
    { -12.0f, 2.3f, 0.0f },
    { -12.0f, 2.3f, 0.0f },
    { -12.0f, 2.3f, 0.0f },
    { -10.5f, 2.3f, 0.0f },
    { -10.5f, 2.3f, 0.0f },
    { -10.5f, 2.3f, 0.0f },
    { -25.5f, 3.7f, 0.0f },
    { -25.5f, 3.7f, 0.0f },
    { -25.5f, 3.7f, 0.0f },
    { -15.6f, 0.0f, 0.0f },
};

const s32 la_car_choice[32] = {
    0, 1, 2, 3, 4, 5, 6, 7,
    8, 0, 1, 2, 3, 4, 5, 0,
    1, 2, 3, 4, 5, 0, 1, 2,
    3, 4, 5, 0, 1, 2, 3, 4,
};

const MotionData *la_road_motions[46] = {
    la_road_motion_0, la_road_motion_1, la_road_motion_2, la_road_motion_3,
    la_road_motion_4, la_road_motion_5, la_road_motion_6, la_road_motion_7,
    la_road_motion_8, la_road_motion_9, la_road_motion_10, la_road_motion_11,
    la_road_motion_12, la_road_motion_13, la_road_motion_14, la_road_motion_15,
    la_road_motion_16, la_road_motion_17, la_road_motion_18, la_road_motion_19,
    la_road_motion_20, la_road_motion_21, la_road_motion_22, la_road_motion_23,
    la_road_motion_24, la_road_motion_25, la_road_motion_26, la_road_motion_27,
    la_road_motion_28, la_road_motion_29, la_road_motion_30, la_road_motion_31,
    la_road_motion_32, la_road_motion_33, la_road_motion_34, la_road_motion_35,
    la_road_motion_36, la_road_motion_37, la_road_motion_38, la_road_motion_39,
    la_road_motion_40, la_road_motion_41, la_road_motion_42, la_road_motion_43,
    la_road_motion_44, la_road_motion_45,
};
const ShapeMap *la_car_maps[10] = {
    car_0_map, car_0_map, car_0_map, car_1_map,
    car_1_map, car_1_map, car_2_map, car_2_map,
    car_2_map, car_3_map,
};
const MeshFace *la_car_meshes[10] = {
    car_0_mesh, car_0_mesh, car_0_mesh, car_1_mesh,
    car_1_mesh, car_1_mesh, car_2_mesh, car_2_mesh,
    car_2_mesh, car_3_mesh,
};

void la_create_traffic(void)
{
    s32 all = 0;
    s32 second = 0;
    s32 first = 0;
    s32 third = 0;
    u32 road;
    s32 i;
    f32 count;
    s32 step;
    s32 model;
    Vehicle *car;

    for (road = 0; road < ROADS; road++) {
        count = la_road_car_counts[road];
        step = la_road_times[road] / count;
        for (i = 0; i < (s32)count; i++) {
            car = vehicle_create(VEHICLE_CAR, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            model = la_car_choice[random_range(0, 31)];
            car_setup(car, la_road_motions[road], i * step + random_range(0, step), &la_car_models[model],
                &la_car_front_places[model], &la_car_rear_places[model],
                la_car_maps[model], la_car_meshes[model]);

            switch (road) {
            case 0: case 1: case 2: case 3: case 4:
            case 5: case 6: case 7: case 8: case 9:
            case 18: case 19: case 20: case 21:
            case 22: case 23: case 24: case 25:
                car->flags |= VEHICLE_HIDDEN;
                break;
            case 26: case 27: case 28: case 29:
                car->flags |= VEHICLE_HIDDEN;
                la_first_road_cars[first++] = car;
                la_first_road_cars[first] = 0;
                break;
            case 34: case 35: case 36: case 37:
                car->flags |= VEHICLE_HIDDEN;
                la_second_road_cars[second++] = car;
                la_second_road_cars[second] = 0;
                break;
            case 42: case 43: case 44: case 45:
                car->flags |= VEHICLE_HIDDEN;
                la_third_road_cars[third++] = car;
                la_third_road_cars[third] = 0;
                break;
            }
            la_all_cars[all++] = car;
            la_all_cars[all] = 0;
        }
    }
    la_create_parked_cars();
}

const CarModels la_parked_car_models[20] = {
    { 4310, 1171, 1174, 1181, 1183, 1180, 0, 0 },
    { 4311, 1171, 1174, 1181, 1183, 1180, 0, 0 },
    { 4312, 1171, 1174, 1181, 1183, 1180, 0, 0 },
    { 4314, 1171, 1174, 1181, 1183, 1180, 0, 0 },
    { 4315, 1171, 1174, 1181, 1183, 1180, 0, 0 },
    { 4316, 1171, 1174, 1181, 1183, 1180, 0, 0 },
    { 4309, 1171, 1174, 1181, 1183, 1180, 1, 1 },
    { 5132, 5126, 5129, 5136, 5138, 5135, 0, 0 },
    { 4302, 1171, 1174, 1181, 1183, 1180, 0, 1 },
    { 1177, 1171, 1174, 1181, 1183, 1180, 0, 0 },
    { 1178, 1172, 1175, 1181, 1183, 1180, 0, 0 },
    { 1179, 1173, 1176, 1181, 1183, 1180, 0, 0 },
    { 5132, 5126, 5129, 5136, 5138, 5135, 0, 0 },
    { 5133, 5127, 5130, 5136, 5138, 5135, 0, 0 },
    { 5134, 5128, 5131, 5136, 5138, 5135, 0, 0 },
    { 1118, 1112, 1115, 1122, 1124, 1121, 1, 0 },
    { 1119, 1113, 1116, 1122, 1124, 1121, 1, 0 },
    { 1120, 1114, 1117, 1122, 1124, 1121, 1, 0 },
    { 4303, 1171, 1174, 1181, 1183, 1180, 0, 1 },
    { 6335, 1171, 1174, 1181, 1183, 1180, 0, 1 },
};

const Vec la_parked_front_places[20] = {
    { 14.5f, 2.3f, 0.0f },
    { 14.5f, 2.3f, 0.0f },
    { 14.5f, 2.3f, 0.0f },
    { 14.5f, 2.3f, 0.0f },
    { 14.5f, 2.3f, 0.0f },
    { 14.5f, 2.3f, 0.0f },
    { 25.0f, 3.7f, 0.0f },
    { 14.4f, 2.3f, 0.0f },
    { 14.5f, 2.3f, 0.0f },
    { 14.5f, 2.3f, 0.0f },
    { 14.5f, 2.3f, 0.0f },
    { 14.5f, 2.3f, 0.0f },
    { 14.4f, 2.3f, 0.0f },
    { 14.4f, 2.3f, 0.0f },
    { 14.4f, 2.3f, 0.0f },
    { 25.0f, 3.7f, 0.0f },
    { 25.0f, 3.7f, 0.0f },
    { 25.0f, 3.7f, 0.0f },
    { 14.5f, 2.3f, 0.0f },
    { 14.5f, 2.3f, 0.0f },
};

const Vec la_parked_rear_places[20] = {
    { -12.0f, 2.3f, 0.0f },
    { -12.0f, 2.3f, 0.0f },
    { -12.0f, 2.3f, 0.0f },
    { -12.0f, 2.3f, 0.0f },
    { -12.0f, 2.3f, 0.0f },
    { -12.0f, 2.3f, 0.0f },
    { -25.5f, 3.7f, 0.0f },
    { -10.5f, 2.3f, 0.0f },
    { -12.0f, 2.3f, 0.0f },
    { -12.0f, 2.3f, 0.0f },
    { -12.0f, 2.3f, 0.0f },
    { -12.0f, 2.3f, 0.0f },
    { -10.5f, 2.3f, 0.0f },
    { -10.5f, 2.3f, 0.0f },
    { -10.5f, 2.3f, 0.0f },
    { -25.5f, 3.7f, 0.0f },
    { -25.5f, 3.7f, 0.0f },
    { -25.5f, 3.7f, 0.0f },
    { -12.0f, 2.3f, 0.0f },
    { -12.0f, 2.3f, 0.0f },
};

const ShapeMap *la_parked_car_maps[20] = {
    car_0_map, car_0_map, car_0_map, car_0_map,
    car_0_map, car_0_map, car_2_map, car_1_map,
    parked_car_0_map, car_0_map, car_0_map, car_0_map,
    car_1_map, car_1_map, car_1_map, car_2_map,
    car_2_map, car_2_map, parked_car_0_map, parked_car_1_map,
};
const MeshFace *la_parked_car_meshes[20] = {
    car_0_mesh, car_0_mesh, car_0_mesh, car_0_mesh,
    car_0_mesh, car_0_mesh, car_2_mesh, car_1_mesh,
    parked_car_0_mesh, car_0_mesh, car_0_mesh, car_0_mesh,
    car_1_mesh, car_1_mesh, car_1_mesh, car_2_mesh,
    car_2_mesh, car_2_mesh, parked_car_0_mesh, parked_car_1_mesh,
};

void la_create_parked_cars(void)
{
    s32 i, count;
    const Place *place;
    const s32 *model;
    Vehicle *car;

    count = 0;

    place = la_wreck_places;
    model = la_wreck_models;
    for (i = 0; i < la_wreck_count; i++, place++, model++) {
        car = vehicle_create(VEHICLE_PARKED_CAR, AT_PLACE(place));
        parked_car_setup(car, 0, 0.0f, &la_parked_car_models[*model], &la_parked_front_places[*model],
            &la_parked_rear_places[*model], la_parked_car_maps[*model], la_parked_car_meshes[*model]);
        parked_car_set_whole(car, 0);
        la_parked_cars[count] = car;
        count++;
    }

    place = la_parked_places;
    model = la_parked_models;
    for (i = 0; i < la_parked_count; i++, place++, model++) {
        car = vehicle_create(VEHICLE_PARKED_CAR, AT_PLACE(place));
        parked_car_setup(car, 0, 0.0f, &la_parked_car_models[*model], &la_parked_front_places[*model],
            &la_parked_rear_places[*model], la_parked_car_maps[*model], la_parked_car_meshes[*model]);
        la_parked_cars[count] = car;
        count++;
    }
    la_parked_cars[count] = 0;
}

void la_remove_wrecks(void)
{
    s32 i;

    for (i = 0; i < la_wreck_count; i++)
        la_parked_cars[i]->flags |= VEHICLE_DELETE;
}

void la_change_traffic(void)
{
}

void la_toggle_second_road(void)
{
    s32 i;

    for (i = 0; la_second_road_cars[i]; i++)
        la_third_road_cars[i]->flags ^= VEHICLE_HIDDEN;
}

void la_toggle_first_road(void)
{
    s32 i;

    for (i = 0; la_first_road_cars[i]; i++)
        la_third_road_cars[i]->flags ^= VEHICLE_HIDDEN;
}

void la_hide_half_traffic(void)
{
    s32 i = 0;

    while (la_all_cars[i]) {
        la_all_cars[i]->flags |= VEHICLE_HIDDEN;
        i++;
        if (la_all_cars[i])
            i++;
    }
}

void la_hide_most_traffic(void)
{
    s32 i = 0;

    while (la_all_cars[i]) {
        la_all_cars[i]->flags |= VEHICLE_HIDDEN;
        i++;
        if (la_all_cars[i]) {
            la_all_cars[i]->flags |= VEHICLE_HIDDEN;
            i++;
        }
        if (la_all_cars[i])
            i++;
    }
}

void la_boss_traffic_start(void)
{
}

void la_traffic_start(void)
{
}

void la_create_sign(void)
{
    s32 (*visible)(void) = la_sign_in_view;
    Vehicle *sign;

    sign = vehicle_create(VEHICLE_MIRROR, la_sign_place.x, la_sign_place.y, la_sign_place.z, 0, 0, 0);
    mirror_init(sign, la_mirror, 9655, 3758, -0.3f, visible);
    sign = vehicle_create(VEHICLE_SCENERY, -1750.0f, 663.0f, 2200.0f, 0, 0, 0);
    scenery_vehicle_setup(sign, 0, 0, NODES_SIGN, 0.9f, visible);
}

s32 la_sign_visible(void)
{
    return 1;
}

const s32 la_start_explosive_shapes[6] = { 0x6087C3, 0x6085BA, 0x6084F3, 0x60842C, 0x608365, 0x608681 };
const s32 la_start_explosive_radii[6] = { 4953, 4450, 4378, 4509, 4517, 4553 };

void la_create_start_place(Vehicle *parent)
{
    s32 i;
    const ShapeMap *map;
    const MeshFace *mesh;
    const Place *place;

    la_start_object_count = la_start_launcher_count + la_start_explosive_count;
    la_start_objects = heap_alloc(la_start_object_count * sizeof(Vehicle *));
    la_start_breakables = heap_alloc(la_start_breakable_count * sizeof(Vehicle *));
    rom_bank_select(BANK_COLLISION);
    map = job_copy_memory(la_glass_ground_map, 12);
    mesh = job_copy_memory(la_glass_ground_mesh, 168);

    place = la_start_launcher_places;
    for (i = 0; i < la_start_launcher_count; i++, place++) {
        la_start_objects[i] = vehicle_create(VEHICLE_SCENERY, AT_PLACE(place));
        la_start_objects[i]->map = la_start_launcher_maps[i];
        la_start_objects[i]->mesh = la_start_launcher_meshes[i];
        scenery_vehicle_setup(la_start_objects[i], parent, la_start_launcher_models[i], 0, -0.9f,
            la_sign_visible);
    }

    place = la_start_explosive_places;
    for (i = 0; i < la_start_explosive_count; i++, place++) {
        s32 n = i + la_start_launcher_count;

        la_start_objects[n] = vehicle_create(VEHICLE_BREAKABLE, AT_PLACE(place));
        la_start_objects[n]->map = glass_map;
        la_start_objects[n]->mesh = glass_mesh;
        breakable_init(la_start_objects[n], la_start_explosive_shapes[i], la_cube,
            la_start_explosive_radii[i], 184, BREAKABLE_EXPLODE_KEEP, map, mesh);
    }

    place = la_start_breakable_places;
    for (i = 0; i < la_start_breakable_count; i++, place++) {
        la_start_breakables[i] = vehicle_create(VEHICLE_BREAKABLE, AT_PLACE(place));
        la_start_breakables[i]->map = glass_map;
        la_start_breakables[i]->mesh = glass_mesh;
        breakable_init(la_start_breakables[i], 0x609323, la_box, 4893, 1243, BREAKABLE_BREAK_KEEP, map, mesh);
    }

    la_start_containers = vehicle_create(VEHICLE_SCENERY, 535.0f, 3.0f, -2265.0f, 0, 0, 0);
    scenery_vehicle_setup(la_start_containers, parent, 4409, 0, 0.0f, la_sign_visible);
    la_start_containers->map = la_prop_1_map;
    la_start_containers->mesh = la_prop_1_mesh;

    la_start_trucks[0] = vehicle_create(VEHICLE_TRUCK, 293.0772f, 3.0f, -2161.0605f, 0, -21299, 0);
    truck_setup(la_start_trucks[0], 6393, 6394, 6395, truck_map, truck_mesh);
    la_start_trucks[1] = vehicle_create(VEHICLE_TRUCK, 583.8609f, 3.2f, -2438.0f, 0, -25486, 0);
    truck_setup(la_start_trucks[1], 6393, 6394, 6395, truck_map, truck_mesh);
}

void la_remove_start_place(void)
{
    s32 i;

    if (la_start_objects) {
        for (i = 0; i < la_start_object_count; i++)
            la_start_objects[i]->flags |= VEHICLE_DELETE;
        for (i = 0; i < la_start_breakable_count; i++)
            la_start_breakables[i]->flags |= VEHICLE_DELETE;
        heap_free(la_start_objects);
        heap_free(la_start_breakables);
        la_start_objects = la_start_breakables = 0;
        la_start_containers->flags |= VEHICLE_DELETE;
        la_start_trucks[0]->flags |= VEHICLE_DELETE;
        la_start_trucks[1]->flags |= VEHICLE_DELETE;
    }
}

void la_black_end(void)
{
    fire_job_create(1.0f)->wait = 5;
}

void la_black_start(void)
{
    Job *fade = ready_job_create(0.8f);

    fade->wait = 180;
    fade->end = la_black_end;
}

void la_create_posts(void)
{
    s32 i;

    for (i = 0; i < la_freeway_post_count; i++)
        post_create(6399, &la_freeway_post_places[i].position, &la_freeway_post_places[i].rotation, -0.8);
    for (i = 0; i < la_street_post_count; i++)
        post_create(6397, &la_street_post_places[i].position, &la_street_post_places[i].rotation, -0.8);
}

void la_create_street_objects(void)
{
}

const s32 la_street_shapes[3] = { 1361, 1362, 1363 };
const Polygon *const la_street_polygons[3] = { la_pane_0, la_pane_1, la_pane_2 };
const s32 la_street_sizes[3] = { 582, 574, 582 };

const Place *la_street_places[3] = {
    la_first_street_places, la_second_street_places, la_third_street_places
};
const s32 *la_street_counts[3] = { &la_first_street_count, &la_second_street_count, &la_third_street_count };
const ShapeMap *la_street_maps[3] = { la_window_0_map, la_window_1_map, la_window_2_map };
const MeshFace *la_street_meshes[3] = { la_window_0_mesh, la_window_1_mesh, la_window_2_mesh };

void la_create_street_objects_run(StreetJob *job)
{
    const ShapeMap *map;
    const MeshFace *mesh;
    const Place *place;

    switch (job->group) {
    case 0:
        map = job->maps[0];
        mesh = job->meshes[0];
        break;
    case 1:
        map = job->maps[1];
        mesh = job->meshes[1];
        break;
    default:
        map = job->maps[2];
        mesh = job->meshes[2];
        break;
    }

    place = &la_street_places[job->group][job->index];
    glass_pane_init(vehicle_create(VEHICLE_PANE, AT_PLACE(place)), la_street_shapes[job->group],
        la_street_polygons[job->group], la_street_sizes[job->group], map, mesh, 0, 0);
    job->index++;
    if (job->index >= *la_street_counts[job->group]) {
        job->index = 0;
        job->group++;
        if (job->group > 2)
            job->job.flags |= JOB_END;
    }
}

void la_remove_street_objects(void)
{
}

void la_create_bodies(void)
{
    s32 i;

    for (i = 0; i < la_body_count; i++) {
        la_bodies[i] = scenery_create(la_body_models[i], &la_body_places[i].position,
            &la_body_places[i].rotation, -0.8f, 0);
        scenery_set_near(la_bodies[i], 20.0f);
    }
}

void la_remove_bodies(void)
{
    s32 i;

    for (i = 0; i < la_body_count; i++)
        job_delete(la_bodies[i]);
}

void la_scenery_init(f32 *time, s32 *path)
{
    la_ride_time = time;
    la_path_number = path;
    la_start_objects = 0;
    la_screen_frame = 0;
    if (game_state == GAME_PLAY) {
        la_not_playing = 0;
        la_not_playing_copy = 0;
    } else {
        la_not_playing = 1;
        la_not_playing_copy = 1;
    }
    la_spare_state = la_north_hidden = la_inside_tower = 0;
}

char *la_briefing_text =
    "$2DATE:07 AUGUST 2025\nTIME OVER TARGET: 15:00HOURS\n\nOPERATION TIME LIMIT 000SEC$6";

void la_show_briefing(void)
{
    if (game_state == GAME_PLAY) {
        la_briefing_text[73] = time_limit / 6000 + '0';
        la_briefing_text[74] = time_limit / 600 % 10 + '0';
        la_briefing_text[75] = time_limit / 60 % 10 + '0';
        stage_title_job_create(3, 15, 0);
        fade_from_black_start(2, 0.5f);
        text_job_create(14, 26, la_briefing_text, 1)->wait = 30;
    }
}
