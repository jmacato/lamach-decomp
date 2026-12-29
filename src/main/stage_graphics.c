#include "translate.h"
#include "boss.h"
#include "game.h"
#include "render.h"
#include "model.h"
#include "chips.h"
#include "stage.h"
#include "rom/collision.h"
#include "rom/culling.h"
#include "rom/movie.h"

#define SET_MASK 15

#define REFRESH_MAX 80
#define SEND_SIZE_MAX 36000

/* Steps of the polygon data transfer */
#define STEP_SEND 2
#define STEP_WAIT -2

/* A place in a list of textures. The common list has pointers to textures, the lists of the stages have loads. */
typedef union {
    const u32 *words;
    const u32 **textures;
    const TextureLoad *loads;
} TextureList;

extern const u32 *texture_list_refresh_next;
extern const u32 *texture_list_first;
extern TextureList texture_list_next;
extern s32 texture_list_counts[16];
extern s32 texture_list_refresh_count;
extern s32 texture_list_set;
extern s32 texture_list_half_sent;
extern const u32 *polygon_data_address;
extern s32 polygon_data_size;
extern s32 polygon_data_step;

const s32 boss_aircraft_models[] = {
    5846, 5847, 5848, 5849, 5850, 5851, 5852, 5853, 5856, 5857, 5858, 5859, 5860, 5861, 5866, 5867,
    5868, 5869, 5870,
};

const s32 boss_aircraft_broken_models[] = {
    5742, 5743, 5744, 5745, 5746, 5747, 5748, 5749, 5752, 5753, 5754, 5755, 5756, 5757, 5762, 5763,
    5764, 5765, 5766,
};

const Look boss_aircraft_collision[] = {
    SHAPE(boss_aircraft_part_0),
    SHAPE(boss_aircraft_part_1),
    SHAPE(boss_aircraft_part_2),
    SHAPE(boss_aircraft_part_3),
    SHAPE(boss_aircraft_part_4),
    SHAPE(boss_aircraft_part_5),
    SHAPE(boss_aircraft_part_6),
    SHAPE(boss_aircraft_part_7),
    SHAPE(boss_aircraft_part_8),
    SHAPE(boss_aircraft_part_9),
    SHAPE(boss_aircraft_part_10),
    SHAPE(boss_aircraft_part_11),
    SHAPE(boss_aircraft_part_12),
    SHAPE(boss_aircraft_part_13),
    SHAPE(boss_aircraft_part_14),
    SHAPE(boss_aircraft_part_15),
    SHAPE(boss_aircraft_part_16),
    SHAPE(boss_aircraft_part_17),
    SHAPE(boss_aircraft_part_18),
};

const s32 boss_aircraft_right_engine_models[] = {
    5855, 5862, 5863,
};

const s32 boss_aircraft_right_engine_broken_models[] = {
    5751, 5758, 5759,
};

const Look boss_aircraft_right_engine_collision[] = {
    SHAPE(boss_aircraft_right_engine_part_0),
    SHAPE(boss_aircraft_right_engine_part_1),
    SHAPE(boss_aircraft_right_engine_part_2),
};

const s32 boss_aircraft_left_engine_models[] = {
    5854, 5864, 5865,
};

const s32 boss_aircraft_left_engine_broken_models[] = {
    5750, 5760, 5761,
};

const Look boss_aircraft_left_engine_collision[] = {
    SHAPE(boss_aircraft_left_engine_part_0),
    SHAPE(boss_aircraft_left_engine_part_1),
    SHAPE(boss_aircraft_left_engine_part_2),
};

const s32 boss_drone_models[] = {
    5549, 5550, 5551, 5552, 5553, 5554, 5555, 5556, 5557, 5558,
};

const Look boss_drone_collision[] = {
    SHAPE(boss_drone_part_0),
    SHAPE(boss_drone_part_1),
    SHAPE(boss_drone_part_2),
    SHAPE(boss_drone_part_3),
    SHAPE(boss_drone_part_4),
    SHAPE(boss_drone_part_5),
    SHAPE(boss_drone_part_6),
    SHAPE(boss_drone_part_7),
    SHAPE(boss_drone_part_8),
    SHAPE(boss_drone_part_9),
};

const s32 boss_walker_models[] = {
    6420, 6421, 6422, 6423, 6424, 6425, 6426, 6427, 6428, 6430, 6431, 6432, 6433, 6434, 6435, 6436,
    6438, 6439, 6440, 6441, 6442,
};

const s32 boss_walker_broken_models[] = {
    5767, 5768, 5769, 5770, 5771, 5772, 5773, 5774, 5775, 5777, 5778, 5779, 5780, 5781, 5782, 5783,
    5784, 5785, 5786, 5787, 5788,
};

const Look boss_walker_collision[] = {
    SHAPE(boss_walker_part_0),
    SHAPE(boss_walker_part_1),
    SHAPE(boss_walker_part_2),
    SHAPE(boss_walker_part_3),
    SHAPE(boss_walker_part_4),
    SHAPE(boss_walker_part_5),
    SHAPE(boss_walker_part_6),
    SHAPE(boss_walker_part_7),
    SHAPE(boss_walker_part_8),
    SHAPE(boss_walker_part_9),
    SHAPE(boss_walker_part_10),
    SHAPE(boss_walker_part_11),
    SHAPE(boss_walker_part_12),
    SHAPE(boss_walker_part_13),
    SHAPE(boss_walker_part_14),
    SHAPE(boss_walker_part_15),
    SHAPE(boss_walker_part_16),
    SHAPE(boss_walker_part_17),
    SHAPE(boss_walker_part_18),
    SHAPE(boss_walker_part_19),
    SHAPE(boss_walker_part_20),
};

const s32 boss_yosemite_models[] = {
    3957, 3958, 3961, 3962, 3963, 3964, 3965, 3966, 3967, 3970, 3971, 3972, 3973, 3974, 3991, 3992,
    3993, 4006, 4007, 4010, 4011, 4012,
};

const Look boss_yosemite_collision[] = {
    SHAPE(boss_yosemite_part_0),
    SHAPE(boss_yosemite_part_1),
    SHAPE(boss_yosemite_part_2),
    SHAPE(boss_yosemite_part_3),
    SHAPE(boss_yosemite_part_4),
    SHAPE(boss_yosemite_part_5),
    SHAPE(boss_yosemite_part_6),
    SHAPE(boss_yosemite_part_7),
    SHAPE(boss_yosemite_part_8),
    SHAPE(boss_yosemite_part_9),
    SHAPE(boss_yosemite_part_10),
    SHAPE(boss_yosemite_part_11),
    SHAPE(boss_yosemite_part_12),
    SHAPE(boss_yosemite_part_13),
    SHAPE(boss_yosemite_part_14),
    SHAPE(boss_yosemite_part_15),
    SHAPE(boss_yosemite_part_16),
    SHAPE(boss_yosemite_part_17),
    SHAPE(boss_yosemite_part_18),
    SHAPE(boss_yosemite_part_19),
    SHAPE(boss_yosemite_part_20),
    SHAPE(boss_yosemite_part_21),
};

const s32 boss_yosemite_right_arm_models[] = {
    3954, 3956, 3960, 3969, 3976, 3978,
};

const Look boss_yosemite_right_arm_collision[] = {
    SHAPE(boss_yosemite_right_arm_part_0),
    SHAPE(boss_yosemite_right_arm_part_1),
    SHAPE(boss_yosemite_right_arm_part_2),
    SHAPE(boss_yosemite_right_arm_part_3),
    SHAPE(boss_yosemite_right_arm_part_4),
    SHAPE(boss_yosemite_right_arm_part_5),
};

const s32 boss_yosemite_left_arm_models[] = {
    3953, 3955, 3959, 3968, 3975, 3977,
};

const Look boss_yosemite_left_arm_collision[] = {
    SHAPE(boss_yosemite_left_arm_part_0),
    SHAPE(boss_yosemite_left_arm_part_1),
    SHAPE(boss_yosemite_left_arm_part_2),
    SHAPE(boss_yosemite_left_arm_part_3),
    SHAPE(boss_yosemite_left_arm_part_4),
    SHAPE(boss_yosemite_left_arm_part_5),
};

const s32 boss_yosemite_right_launcher_models[] = {
    3980, 3981, 3982, 3988, 3989, 3990, 3995, 3996, 3997, 4003, 4004, 4005, 4009,
};

const Look boss_yosemite_right_launcher_collision[] = {
    SHAPE(boss_yosemite_right_launcher_part_0),
    SHAPE(boss_yosemite_right_launcher_part_1),
    SHAPE(boss_yosemite_right_launcher_part_2),
    SHAPE(boss_yosemite_right_launcher_part_3),
    SHAPE(boss_yosemite_right_launcher_part_4),
    SHAPE(boss_yosemite_right_launcher_part_5),
    SHAPE(boss_yosemite_right_launcher_part_6),
    SHAPE(boss_yosemite_right_launcher_part_7),
    SHAPE(boss_yosemite_right_launcher_part_8),
    SHAPE(boss_yosemite_right_launcher_part_9),
    SHAPE(boss_yosemite_right_launcher_part_10),
    SHAPE(boss_yosemite_right_launcher_part_11),
    SHAPE(boss_yosemite_right_launcher_part_12),
};

const s32 boss_yosemite_left_launcher_models[] = {
    3979, 3983, 3984, 3985, 3986, 3987, 3994, 3998, 3999, 4000, 4001, 4002, 4008,
};

const Look boss_yosemite_left_launcher_collision[] = {
    SHAPE(boss_yosemite_left_launcher_part_0),
    SHAPE(boss_yosemite_left_launcher_part_1),
    SHAPE(boss_yosemite_left_launcher_part_2),
    SHAPE(boss_yosemite_left_launcher_part_3),
    SHAPE(boss_yosemite_left_launcher_part_4),
    SHAPE(boss_yosemite_left_launcher_part_5),
    SHAPE(boss_yosemite_left_launcher_part_6),
    SHAPE(boss_yosemite_left_launcher_part_7),
    SHAPE(boss_yosemite_left_launcher_part_8),
    SHAPE(boss_yosemite_left_launcher_part_9),
    SHAPE(boss_yosemite_left_launcher_part_10),
    SHAPE(boss_yosemite_left_launcher_part_11),
    SHAPE(boss_yosemite_left_launcher_part_12),
};

const s32 boss_yosemite_missile_models[] = {
    929, 930, 931,
};

const Look boss_yosemite_missile_collision[] = {
    SHAPE(boss_yosemite_missile_part_0),
    SHAPE(boss_yosemite_missile_part_1),
    SHAPE(boss_yosemite_missile_part_2),
};

const TextureHeader *texture_list_common[] = {
    texture_common_p0_x0000_y0000_128x128, texture_common_p0_x0000_y0128_128x128,
    texture_common_p0_x0000_y0256_64x128, texture_common_p0_x0000_y0384_64x128,
    texture_common_p0_x0000_y0512_64x128, texture_common_p0_x0000_y0640_64x128,
    texture_common_p0_x0000_y0768_128x64, texture_common_p0_x0000_y0896_64x128,
    texture_common_p0_x0064_y0256_64x128, texture_common_p0_x0064_y0384_64x128,
    texture_common_p0_x0064_y0512_64x128, texture_common_p0_x0064_y0640_64x128,
    texture_common_p0_x0064_y0896_64x128, texture_common_p0_x0128_y0000_64x128,
    texture_common_p0_x0128_y0128_64x128, texture_common_p0_x0128_y0256_64x128,
    texture_common_p0_x0128_y0384_64x128, texture_common_p0_x0000_y0832_128x64,
    texture_common_p0_x0128_y0512_32x256, texture_common_p0_x0128_y0768_64x128, texture_common_p0_x0128_y0896_64x64,
    texture_common_p0_x0128_y0960_64x64, texture_common_p0_x0192_y0000_64x64, texture_common_p0_x0192_y0064_64x64,
    texture_common_p0_x0192_y0128_64x64, texture_common_p0_x0192_y0192_64x64, texture_common_p0_x0192_y0256_64x64,
    texture_common_p0_x0192_y0320_64x64, texture_common_p0_x0192_y0384_64x64, texture_common_p0_x0192_y0448_64x64,
    texture_common_p0_x0192_y0512_64x64, texture_common_p0_x0192_y0576_64x64, texture_common_p0_x0192_y0640_64x64,
    texture_common_p0_x0192_y0704_64x64, texture_common_p0_x0192_y0768_64x64, texture_common_p0_x0192_y0832_64x64,
    texture_common_p0_x0192_y0896_64x64, texture_common_p0_x0192_y0960_64x64, texture_common_p0_x0256_y0000_64x64,
    texture_common_p0_x0256_y0064_64x64, texture_common_p0_x0256_y0128_64x64, texture_common_p0_x0256_y0192_64x64,
    texture_common_p0_x0256_y0256_64x64, texture_common_p0_x0256_y0320_64x64, texture_common_p0_x0256_y0384_64x64,
    texture_common_p0_x0256_y0448_64x64, texture_common_p0_x0256_y0512_64x64, texture_common_p0_x0256_y0576_64x64,
    texture_common_p0_x0256_y0640_64x64, texture_common_p0_x0256_y0704_64x64, texture_common_p0_x0256_y0768_64x64,
    texture_common_p0_x0256_y0832_64x64, texture_common_p0_x0256_y0896_64x64, texture_common_p0_x0256_y0960_64x64,
    texture_common_p0_x0320_y0000_64x64, texture_common_p0_x0320_y0064_64x64, texture_common_p0_x0320_y0128_64x64,
    texture_common_p0_x0320_y0192_64x64, texture_common_p0_x0320_y0256_64x64, texture_common_p0_x0320_y0320_64x64,
    texture_common_p0_x0320_y0384_64x64, texture_common_p0_x0320_y0448_64x64, texture_common_p0_x0320_y0512_64x64,
    texture_common_p0_x0320_y0576_64x64, texture_common_p0_x0320_y0640_64x64, texture_common_p0_x0320_y0704_64x64,
    texture_common_p0_x0320_y0768_64x64, texture_common_p0_x0320_y0832_64x64, texture_common_p0_x0320_y0896_64x64,
    texture_common_p0_x0320_y0960_64x64, texture_common_p0_x0384_y0000_64x64, texture_common_p0_x0384_y0064_64x64,
    texture_common_p0_x0384_y0128_64x64, texture_common_p0_x0384_y0192_64x64, texture_common_p0_x0384_y0256_64x64,
    texture_common_p0_x0384_y0320_64x64, texture_common_p0_x0384_y0384_64x64, texture_common_p0_x0384_y0448_64x64,
    texture_common_p0_x0384_y0512_64x64, texture_common_p0_x0384_y0576_64x64, texture_common_p0_x0384_y0640_64x64,
    texture_common_p0_x0384_y0704_64x64, texture_common_p0_x0384_y0768_64x64, texture_common_p0_x0384_y0832_64x64,
    texture_common_p0_x0384_y0896_64x64, texture_common_p0_x0384_y0960_64x64, texture_common_p0_x0448_y0000_64x64,
    texture_common_p0_x0448_y0064_64x64, texture_common_p0_x0448_y0128_64x64, texture_common_p0_x0448_y0192_64x64,
    texture_common_p0_x0448_y0256_64x64, texture_common_p0_x0448_y0320_64x64, texture_common_p0_x0448_y0384_64x64,
    texture_common_p0_x0448_y0448_64x64, texture_common_p0_x0448_y0512_64x64, texture_common_p0_x0448_y0576_64x64,
    texture_common_p0_x0448_y0640_64x64, texture_common_p0_x0448_y0704_64x64, texture_common_p0_x0448_y0768_64x64,
    texture_common_p0_x0448_y0832_64x64, texture_common_p0_x0448_y0896_64x64, texture_common_p0_x0448_y0960_64x64,
    texture_common_p0_x0512_y0000_64x64, texture_common_p0_x0512_y0064_64x64, texture_common_p0_x0512_y0128_64x64,
    texture_common_p0_x0512_y0192_64x64, texture_common_p0_x0512_y0256_64x64, texture_common_p0_x0512_y0320_64x64,
    texture_common_p0_x0512_y0384_64x64, texture_common_p0_x0512_y0448_64x64, texture_common_p0_x0512_y0512_64x64,
    texture_common_p0_x0512_y0576_64x64, texture_common_p0_x0512_y0640_64x64, texture_common_p0_x0512_y0704_64x64,
    texture_common_p0_x0512_y0768_64x64, texture_common_p0_x0512_y0832_64x64, texture_common_p0_x0512_y0896_64x64,
    texture_common_p0_x0512_y0960_64x64, texture_common_p0_x0576_y0000_64x64, texture_common_p0_x0576_y0064_64x64,
    texture_common_p0_x0576_y0128_64x64, texture_common_p0_x0576_y0192_64x64, texture_common_p0_x0576_y0256_64x64,
    texture_common_p0_x0576_y0320_64x64, texture_common_p0_x0576_y0384_64x64, texture_common_p0_x0576_y0448_64x64,
    texture_common_p0_x0576_y0512_64x64, texture_common_p0_x0576_y0576_64x64, texture_common_p0_x0576_y0640_64x64,
    texture_common_p0_x0576_y0704_64x64, texture_common_p0_x0576_y0768_64x64, texture_common_p0_x0576_y0832_64x64,
    texture_common_p0_x0576_y0896_64x64, texture_common_p0_x0576_y0960_64x64, texture_common_p0_x0640_y0000_64x64,
    texture_common_p0_x0640_y0064_64x64, texture_common_p0_x0640_y0128_64x64, texture_common_p0_x0640_y0192_64x64,
    texture_common_p0_x0640_y0256_64x64, texture_common_p0_x0640_y0320_64x64, texture_common_p0_x0640_y0384_64x64,
    texture_common_p0_x0640_y0448_64x64, texture_common_p0_x0640_y0512_64x64, texture_common_p0_x0640_y0576_64x64,
    texture_common_p0_x0640_y0640_64x64, texture_common_p0_x0640_y0704_64x64, texture_common_p0_x0640_y0768_64x64,
    texture_common_p0_x0640_y0832_64x64, texture_common_p0_x0640_y0896_64x64, texture_common_p0_x0640_y0960_64x64,
    texture_common_p0_x0704_y0000_64x64, texture_common_p0_x0704_y0064_64x64, texture_common_p0_x0704_y0128_64x64,
    texture_common_p0_x0704_y0192_64x64, texture_common_p0_x0704_y0256_64x64, texture_common_p0_x0704_y0320_64x64,
    texture_common_p0_x0704_y0384_64x64, texture_common_p0_x0704_y0448_64x64, texture_common_p0_x0704_y0512_64x64,
    texture_common_p0_x0704_y0576_64x64, texture_common_p0_x0704_y0640_64x64, texture_common_p0_x0704_y0704_64x64,
    texture_common_p0_x0704_y0768_64x64, texture_common_p0_x0704_y0832_64x64, texture_common_p0_x0704_y0896_64x64,
    texture_common_p0_x0704_y0960_64x64, texture_common_p0_x0768_y0000_64x64, texture_common_p0_x0768_y0064_64x64,
    texture_common_p0_x0768_y0128_64x64, texture_common_p0_x0768_y0192_64x64, texture_common_p0_x0768_y0256_64x64,
    texture_common_p0_x0768_y0320_64x64, texture_common_p0_x0768_y0384_64x64, texture_common_p0_x0768_y0448_64x64,
    texture_common_p0_x0768_y0512_64x64, texture_common_p0_x0768_y0576_64x64, texture_common_p0_x0768_y0640_64x64,
    texture_common_p0_x0768_y0704_64x64, texture_common_p0_x0768_y0768_64x64, texture_common_p0_x0768_y0832_64x64,
    texture_common_p0_x0768_y0896_64x64, texture_common_p0_x0768_y0960_128x32, texture_common_p0_x0832_y0000_64x64,
    texture_common_p0_x0832_y0064_64x64, texture_common_p0_x0832_y0128_64x64, texture_common_p0_x0832_y0192_64x64,
    texture_common_p0_x0832_y0256_64x64, texture_common_p0_x0832_y0320_64x64, texture_common_p0_x0832_y0384_64x64,
    texture_common_p0_x0832_y0448_64x64, texture_common_p0_x0832_y0512_64x64, texture_common_p0_x0768_y0992_128x32,
    texture_common_p0_x0832_y0576_64x64, texture_common_p0_x0896_y0000_128x32, texture_common_p0_x0832_y0640_64x64,
    texture_common_p0_x0832_y0704_64x64, texture_common_p0_x0832_y0768_64x64, texture_common_p0_x0832_y0832_64x64,
    texture_common_p0_x0832_y0896_64x64, texture_common_p0_x0896_y0064_64x64, texture_common_p0_x0896_y0128_64x64,
    texture_common_p0_x0896_y0192_64x64, texture_common_p0_x0896_y0256_64x64, texture_common_p0_x0896_y0320_64x64,
    texture_common_p0_x0160_y0512_32x128, texture_common_p0_x0896_y0384_64x64, texture_common_p0_x0896_y0448_64x64,
    texture_common_p0_x0896_y0512_64x64, texture_common_p0_x0896_y0576_64x64, texture_common_p0_x0896_y0640_64x64,
    texture_common_p0_x0896_y0704_64x64, texture_common_p0_x0896_y0768_64x64, texture_common_p0_x0896_y0832_64x64,
    texture_common_p0_x0896_y0896_64x64, texture_common_p0_x0896_y0960_64x64, texture_common_p0_x0960_y0064_64x64,
    texture_common_p0_x0960_y0128_64x64, texture_common_p0_x0960_y0192_64x64, texture_common_p0_x0960_y0256_64x64,
    texture_common_p0_x0960_y0320_64x64, texture_common_p0_x0960_y0384_64x64, texture_common_p0_x0160_y0640_32x128,
    texture_common_p0_x0960_y0448_64x64, texture_common_p0_x0960_y0512_64x64, texture_common_p0_x0960_y0576_64x64,
    texture_common_p0_x0960_y0640_64x64, texture_common_p0_x0960_y0704_64x64, texture_common_p0_x0960_y0768_64x64,
    texture_common_p0_x0960_y0832_64x64, texture_common_p0_x0960_y0896_64x64, texture_common_p0_x0960_y0960_64x64,
    texture_common_p0_x1024_y0000_64x64, texture_common_p0_x0896_y0032_128x32, texture_common_p0_x1024_y0064_64x64,
    texture_common_p0_x1024_y0128_64x64, texture_common_p0_x1024_y0192_64x64, texture_common_p0_x1024_y0256_64x64,
    texture_common_p0_x1024_y0320_64x64, texture_common_p0_x1024_y0384_64x64, texture_common_p0_x1024_y0448_64x64,
    texture_common_p0_x1088_y0000_64x64, texture_common_p0_x1088_y0064_64x64, texture_common_p0_x1088_y0128_32x128,
    texture_common_p0_x1088_y0256_64x64, texture_common_p0_x1088_y0320_64x64, texture_common_p0_x1088_y0384_64x64,
    texture_common_p0_x1088_y0448_64x64, texture_common_p0_x1152_y0000_64x64, texture_common_p0_x1152_y0064_64x64,
    texture_common_p0_x1152_y0128_64x64, texture_common_p0_x1152_y0192_64x64, texture_common_p0_x1152_y0256_64x64,
    texture_common_p0_x1152_y0320_64x64, texture_common_p0_x1152_y0384_64x64, texture_common_p0_x1152_y0448_64x64,
    texture_common_p0_x1216_y0000_64x64, texture_common_p0_x1216_y0064_64x64, texture_common_p0_x1216_y0128_64x64,
    texture_common_p0_x1216_y0192_64x64_low, texture_common_p0_x1216_y0192_64x64_high,
    texture_common_p0_x1216_y0256_64x64_low, texture_common_p0_x1216_y0256_64x64_high,
    texture_common_p0_x1216_y0320_64x64_low, texture_common_p0_x1216_y0320_64x64_high,
    texture_common_p0_x1216_y0384_64x64_low, texture_common_p0_x1280_y0000_128x32_low,
    texture_common_p0_x1120_y0128_32x64, texture_common_p0_x1216_y0448_64x32, texture_common_p0_x1120_y0192_32x64,
    texture_common_p0_x1280_y0064_32x64, texture_common_p0_x1216_y0480_64x32, texture_common_p0_x1280_y0032_64x32,
    texture_common_p0_x1280_y0128_64x32, texture_common_p0_x1280_y0160_64x32, texture_common_p0_x1280_y0192_32x64,
    texture_common_p0_x1280_y0256_64x32, texture_common_p0_x1280_y0320_32x64, texture_common_p0_x1280_y0288_64x32,
    texture_common_p0_x1280_y0384_64x32, texture_common_p0_x1280_y0448_32x64, texture_common_p0_x1280_y0416_64x32,
    texture_common_p0_x1344_y0032_64x32, texture_common_p0_x1344_y0064_64x32, texture_common_p0_x1312_y0064_32x64,
    texture_common_p0_x1312_y0192_32x64, texture_common_p0_x1344_y0096_64x32, texture_common_p0_x1344_y0128_64x32,
    texture_common_p0_x1312_y0320_32x64, texture_common_p0_x1312_y0448_32x64, texture_common_p0_x1344_y0160_64x32,
    texture_common_p0_x1344_y0192_64x32, texture_common_p0_x1344_y0256_32x64, texture_common_p0_x1344_y0224_64x32,
    texture_common_p0_x1344_y0320_64x32, texture_common_p0_x1344_y0352_64x32, texture_common_p0_x1344_y0384_64x32,
    texture_common_p0_x1344_y0416_64x32, texture_common_p0_x1344_y0448_64x32, texture_common_p0_x1344_y0480_64x32,
    texture_common_p0_x1408_y0000_64x32, texture_common_p0_x1376_y0256_32x64, texture_common_p0_x1408_y0064_32x64,
    texture_common_p0_x1408_y0032_64x32, texture_common_p0_x1408_y0128_32x64, texture_common_p0_x1408_y0192_64x32,
    texture_common_p0_x1408_y0256_32x64, texture_common_p0_x1408_y0320_32x64, texture_common_p0_x1408_y0384_32x64,
    texture_common_p0_x1408_y0448_32x64, texture_common_p0_x1408_y0224_64x32, texture_common_p0_x1440_y0064_32x64,
    texture_common_p0_x1472_y0000_64x32, texture_common_p0_x1440_y0128_32x64, texture_common_p0_x1472_y0032_64x32,
    texture_common_p0_x1472_y0064_64x32, texture_common_p0_x1440_y0256_32x64, texture_common_p0_x1440_y0320_32x64,
    texture_common_p0_x1440_y0384_32x64, texture_common_p0_x1472_y0096_64x32, texture_common_p0_x1472_y0128_64x32,
    texture_common_p0_x1472_y0160_64x32, texture_common_p0_x1472_y0192_64x32, texture_common_p0_x1472_y0224_64x32,
    texture_common_p0_x1472_y0256_64x32, texture_common_p0_x1440_y0448_32x64, texture_common_p0_x1472_y0288_64x32,
    texture_common_p0_x1472_y0320_64x32, texture_common_p0_x1472_y0352_64x32, texture_common_p0_x1472_y0384_64x32,
    texture_common_p0_x1472_y0416_64x32, texture_common_p0_x1472_y0448_64x32,
    texture_common_p0_x1216_y0384_64x32_high, texture_common_p0_x1216_y0416_64x32_high,
    texture_common_p0_x1280_y0000_64x32_high, texture_common_p0_x1536_y0000_32x64_low,
    texture_common_p0_x1536_y0000_32x64_high, texture_common_p0_x1536_y0064_32x64_low,
    texture_common_p0_x1536_y0064_32x64_high, texture_common_p0_x1536_y0128_32x64_low,
    texture_common_p0_x1472_y0480_32x32, texture_common_p0_x1504_y0480_32x32, texture_common_p0_x1536_y0192_32x32,
    texture_common_p0_x1536_y0224_32x32, texture_common_p0_x1536_y0256_32x32, texture_common_p0_x1536_y0288_32x32,
    texture_common_p0_x1536_y0320_32x32, texture_common_p0_x1536_y0352_32x32, texture_common_p0_x1536_y0384_32x32,
    texture_common_p0_x1536_y0416_32x32, texture_common_p0_x1536_y0448_32x32, texture_common_p0_x1536_y0480_32x32,
    texture_common_p0_x1568_y0000_32x32, texture_common_p0_x1568_y0032_32x32, texture_common_p0_x1568_y0064_32x32,
    texture_common_p0_x1568_y0096_32x32, texture_common_p0_x1568_y0128_32x32, texture_common_p0_x1568_y0160_32x32,
    texture_common_p0_x1568_y0192_32x32, texture_common_p0_x1568_y0224_32x32, texture_common_p0_x1568_y0256_32x32,
    texture_common_p0_x1568_y0288_32x32, texture_common_p0_x1568_y0320_32x32, texture_common_p0_x1568_y0352_32x32,
    texture_common_p0_x1568_y0384_32x32, texture_common_p0_x1568_y0416_32x32, texture_common_p0_x1568_y0448_32x32,
    texture_common_p0_x1568_y0480_32x32, texture_common_p0_x1600_y0000_32x32, texture_common_p0_x1600_y0032_32x32,
    texture_common_p0_x1600_y0064_32x32, texture_common_p0_x1600_y0096_32x32, texture_common_p0_x1600_y0128_32x32,
    texture_common_p0_x1600_y0160_32x32, texture_common_p0_x1600_y0192_32x32, texture_common_p0_x1600_y0224_32x32,
    texture_common_p0_x1600_y0256_32x32, texture_common_p0_x1600_y0288_32x32, texture_common_p0_x1600_y0320_32x32,
    texture_common_p0_x1600_y0352_32x32, texture_common_p0_x1600_y0384_32x32, texture_common_p0_x1600_y0416_32x32,
    texture_common_p0_x1600_y0448_32x32, texture_common_p0_x1600_y0480_32x32, texture_common_p0_x1632_y0000_32x32,
    texture_common_p0_x1632_y0032_32x32, texture_common_p0_x1632_y0064_32x32, texture_common_p0_x1632_y0096_32x32,
    texture_common_p0_x1632_y0128_32x32, texture_common_p0_x1632_y0160_32x32, texture_common_p0_x1632_y0192_32x32,
    texture_common_p0_x1632_y0224_32x32, texture_common_p0_x1632_y0256_32x32, texture_common_p0_x1632_y0288_32x32,
    texture_common_p0_x1632_y0320_32x32, texture_common_p0_x1632_y0352_32x32, texture_common_p0_x1632_y0384_32x32,
    texture_common_p0_x1632_y0416_32x32, texture_common_p0_x1632_y0448_32x32, texture_common_p0_x1632_y0480_32x32,
    texture_common_p0_x1664_y0000_32x32, texture_common_p0_x1664_y0032_32x32, texture_common_p0_x1664_y0064_32x32,
    texture_common_p0_x1664_y0096_32x32, texture_common_p0_x1664_y0128_32x32, texture_common_p0_x1664_y0160_32x32,
    texture_common_p0_x1664_y0192_32x32, texture_common_p0_x1664_y0224_32x32, texture_common_p0_x1664_y0256_32x32,
    texture_common_p0_x1664_y0288_32x32, texture_common_p0_x1664_y0320_32x32, texture_common_p0_x1664_y0352_32x32,
    texture_common_p0_x1664_y0384_32x32, texture_common_p0_x1664_y0416_32x32, texture_common_p0_x1664_y0448_32x32,
    texture_common_p0_x1664_y0480_32x32, texture_common_p0_x1696_y0000_32x32, texture_common_p0_x1696_y0032_32x32,
    texture_common_p0_x1696_y0064_32x32, texture_common_p0_x1696_y0096_32x32, texture_common_p0_x1696_y0128_32x32,
    texture_common_p0_x1696_y0160_32x32, texture_common_p0_x1696_y0192_32x32, texture_common_p0_x1696_y0224_32x32,
    texture_common_p0_x1696_y0256_32x32, texture_common_p0_x1696_y0288_32x32, texture_common_p0_x1696_y0320_32x32,
    texture_common_p0_x1696_y0352_32x32, texture_common_p0_x1696_y0384_32x32, texture_common_p0_x1696_y0416_32x32,
    texture_common_p0_x1696_y0448_32x32, texture_common_p0_x1696_y0480_32x32, texture_common_p0_x1728_y0000_32x32,
    texture_common_p0_x1728_y0032_32x32, texture_common_p0_x1728_y0064_32x32, texture_common_p0_x1728_y0096_32x32,
    texture_common_p0_x1728_y0128_32x32, texture_common_p0_x1728_y0160_32x32, texture_common_p0_x1728_y0192_32x32,
    texture_common_p0_x1728_y0224_32x32, texture_common_p0_x1728_y0256_32x32, texture_common_p0_x1728_y0288_32x32,
    texture_common_p0_x1728_y0320_32x32, texture_common_p0_x1728_y0352_32x32, texture_common_p0_x1728_y0384_32x32,
    texture_common_p0_x1728_y0416_32x32, texture_common_p0_x1728_y0448_32x32, texture_common_p0_x1728_y0480_32x32,
    texture_common_p0_x1760_y0000_32x32, texture_common_p0_x1760_y0032_32x32, texture_common_p0_x1760_y0064_32x32,
    texture_common_p0_x1760_y0096_32x32, texture_common_p0_x1760_y0128_32x32, texture_common_p0_x1760_y0160_32x32,
    texture_common_p0_x1760_y0192_32x32, texture_common_p0_x1760_y0224_32x32, texture_common_p0_x1760_y0256_32x32,
    texture_common_p0_x1760_y0288_32x32, texture_common_p0_x1760_y0320_32x32, texture_common_p0_x1760_y0352_32x32,
    texture_common_p0_x1760_y0384_32x32, texture_common_p0_x1760_y0416_32x32, texture_common_p0_x1760_y0448_32x32,
    texture_common_p0_x1760_y0480_32x32, texture_common_p0_x1792_y0000_32x32, texture_common_p0_x1792_y0032_32x32,
    texture_common_p0_x1792_y0064_32x32, texture_common_p0_x1792_y0096_32x32, texture_common_p0_x1792_y0128_32x32,
    texture_common_p0_x1792_y0160_32x32, texture_common_p0_x1792_y0192_32x32, texture_common_p0_x1792_y0224_32x32,
    texture_common_p0_x1792_y0256_32x32, texture_common_p0_x1792_y0288_32x32, texture_common_p0_x1792_y0320_32x32,
    texture_common_p0_x1792_y0352_32x32, texture_common_p0_x1792_y0384_32x32, texture_common_p0_x1792_y0416_32x32,
    texture_common_p0_x1792_y0448_32x32, texture_common_p0_x1792_y0480_32x32, texture_common_p0_x1824_y0000_32x32,
    texture_common_p0_x1824_y0032_32x32, texture_common_p0_x1824_y0064_32x32, texture_common_p0_x1824_y0096_32x32,
    texture_common_p0_x1824_y0128_32x32, texture_common_p0_x1824_y0160_32x32, texture_common_p0_x1824_y0192_32x32,
    texture_common_p0_x1824_y0224_32x32, texture_common_p0_x1824_y0256_32x32, texture_common_p0_x1824_y0288_32x32,
    texture_common_p0_x1824_y0320_32x32, texture_common_p0_x1824_y0352_32x32, texture_common_p0_x1824_y0384_32x32,
    texture_common_p0_x1824_y0416_32x32, texture_common_p0_x1824_y0448_32x32, texture_common_p0_x1824_y0480_32x32,
    texture_common_p0_x1344_y0000_32x32_high, texture_common_p0_x1376_y0000_32x32_high,
    texture_common_p0_x1536_y0128_32x32_high, texture_common_p0_x1536_y0160_32x32_high,
    texture_common_p0_x1856_y0000_32x32_low, texture_common_p0_x1856_y0000_32x32_high,
    texture_common_p0_x1856_y0032_32x32_low, texture_common_p0_x1856_y0032_32x32_high,
    texture_common_p0_x1856_y0064_32x32_low, texture_common_p0_x1856_y0064_32x32_high,
    texture_common_p0_x1856_y0096_32x32_low, texture_common_p0_x1856_y0096_32x32_high,
    texture_common_p0_x1856_y0128_32x32_low, texture_common_p0_x1856_y0128_32x32_high,
    texture_common_p0_x1856_y0160_32x32_low, texture_common_p0_x1856_y0160_32x32_high,
    texture_common_p0_x1856_y0192_32x32_low, texture_common_p0_x1856_y0192_32x32_high,
    texture_common_p0_x1856_y0224_32x32_low, texture_common_p0_x1856_y0224_32x32_high,
    texture_common_p0_x1856_y0256_32x32_low, texture_common_p0_x1856_y0256_32x32_high,
    texture_common_p0_x1856_y0288_32x32_low, 0,
};

s32 texture_list_test[] = {
    0x00B00000, 0x01F4B040, 0x0001000C, 0x00B02000, 0x02F4B040, 0x0000555C,
    0x00B02AAA, 0x01F4B240, 0x0001000C, 0x00B04AAA, 0x02F4B240, 0x0000555C,
    0x00B05554, 0x01F4B440, 0x0001000C, 0x00B07554, 0x02F4B440, 0x0000555C,
    0x00B07FFE, 0x01F4B640, 0x0001000C, 0x00B09FFE, 0x02F4B640, 0x0000555C,
    0x00B0AAA8, 0x01F4B840, 0x0001000C, 0x00B0CAA8, 0x02F4B840, 0x0000555C,
    0x00B0D552, 0x01F4BA40, 0x0001000C, 0x00B0F552, 0x02F4BA40, 0x0000555C,
    0x00B0FFFC, 0x01F4BC40, 0x0001000C, 0x00B11FFC, 0x02F4BC40, 0x0000555C,
    0x00B12AA6, 0x01F4BE40, 0x0001000C, 0x00B14AA6, 0x02F4BE40, 0x0000555C,
    0x00B15550, 0x01F2B044, 0x0000800C, 0x00B16550, 0x02F2B044, 0x00002AAC,
    0x00B16AA4, 0x01F27144, 0x0000400C, 0x00B172A4, 0x02F27144, 0x0000155C,
    0x00B1754E, 0x01F27244, 0x0000400C, 0x00B17D4E, 0x02F27244, 0x0000155C,
    0x00B17FF8, 0x01F27344, 0x0000400C, 0x00B187F8, 0x02F27344, 0x0000155C,
    0x00B18AA2, 0x01F27444, 0x0000400C, 0x00B192A2, 0x02F27444, 0x0000155C,
    0x00B1954C, 0x01F27544, 0x0000400C, 0x00B19D4C, 0x02F27544, 0x0000155C,
    0x00B19FF6, 0x01F03644, 0x0000100C, 0x00B1A1F6, 0x02F03644, 0x0000055C,
    0x00B1A2A0, 0x01F036C4, 0x0000100C, 0x00B1A4A0, 0x02F036C4, 0x0000055C,
    0,
};

s32 texture_list_yosemite[] = {
#include "assets/00708D44.inc"
};

s32 texture_list_los_angeles[] = {
#include "assets/0070A2C0.inc"
};

s32 texture_list_las_vegas[] = {
#include "assets/0070D7A4.inc"
};

s32 texture_list_alcatraz[] = {
#include "assets/007100A0.inc"
};

s32 texture_list_valley_of_fire[] = {
#include "assets/007126E4.inc"
};

void texture_list_select_bank(void)
{
    rom_bank_select(BANK_OPENING);
}

void texture_list_clear(void)
{
    texture_list_first = texture_list_next.words = 0;
    texture_list_refresh_count = 0;
    texture_list_set = -1;
    texture_list_half_sent = 0;
}

/* Set 0 is for all stages, the others are for stage_number + 1. */
void *texture_lists[16] = {
    texture_list_common, texture_list_test, texture_list_los_angeles, texture_list_las_vegas,
    texture_list_valley_of_fire, texture_list_alcatraz, texture_list_yosemite, texture_list_test,
    0, 0, 0, 0, 0, 0, 0, 0,
};

void texture_list_start(s32 set)
{
    s32 index;

    texture_list_clear();
    texture_list_next.words = texture_lists[index = set & SET_MASK];
    texture_list_first = texture_list_next.words;
    texture_list_set = index;
}

void polygon_data_clear(void)
{
    polygon_data_step = 0;
}

void polygon_data_start(const u32 *address, s32 size)
{
    polygon_data_address = address;
    polygon_data_size = size;
    polygon_data_step = 8;
}

const s32 polygon_data_steps[] = {
    0, STEP_WAIT, STEP_WAIT, STEP_WAIT, STEP_WAIT, STEP_SEND, 1, -1, 0,
};

void polygon_data_send(void)
{
    s32 command;

    if (polygon_data_step) {
        command = polygon_data_steps[--polygon_data_step];
        switch (command) {
        case -1:
        case 0:
        case 1:
            mercury_set_mode(command);
            break;
        case STEP_SEND:
            rom_bank_select(BANK_CULLING);
            static_nodes_load(polygon_data_address, polygon_data_size);
            static_nodes_reset();
            break;
        }
    }
}

const u32 *polygon_data_addresses[16] = {
    0, 0, la_nodes, vegas_nodes, valley_nodes, alcatraz_nodes, yosemite_nodes,
};

s32 polygon_data_sizes[16] = {
    0, 0, la_nodes_size / 4, vegas_nodes_size / 4, valley_nodes_size / 4,
    alcatraz_nodes_size / 4, yosemite_nodes_size / 4,
};

s32 stage_graphics_load(s32 set)
{
    if (set < 0) {
        return 0;
    }
    set &= SET_MASK;
    texture_list_start(set);
    if (set > 0) {
        polygon_data_start(polygon_data_addresses[set], polygon_data_sizes[set]);
    }
    return texture_list_counts[set];
}

void texture_list_send(void)
{
    s32 count;
    s32 size;

    if (texture_list_set == 0 || texture_list_refresh_count != 0) {
        if (texture_list_half_sent == 0) {
            if (*texture_list_next.words) {
                texture_list_select_bank();
                texture_list_next.textures = texture_load_top(texture_list_next.textures, 0);
                texture_list_half_sent = 1;
            }
        } else {
            texture_list_select_bank();
            texture_load_mipmaps(0);
            texture_list_half_sent = 0;
        }
    } else {
        count = 0;
        if (*texture_list_next.words) {
            size = texture_list_next.loads->size;
            do {
                texture_list_next.words = texture_send_vrom(texture_list_next.words, 1);
                count++;
                size += texture_list_next.loads->size;
                if (count > 1 || size > SEND_SIZE_MAX) {
                    return;
                }
            } while (*texture_list_next.words);
        }
    }
}

void texture_list_refresh(void)
{
    texture_list_refresh_count = REFRESH_MAX;
    if (texture_list_refresh_next == 0) {
        texture_list_refresh_next = texture_lists[0];
    }
    texture_list_first = texture_list_next.words = texture_list_refresh_next;
}

void polygon_data_run(void)
{
    polygon_data_send();
}

void texture_list_run(void)
{
    volatile s32 i;
    volatile s32 square;

    if (polygon_data_step == 0 && model_limit && texture_list_next.words) {
        for (i = 0; i < 15000; i++) {
            square = i * i;
        }
        if (texture_list_refresh_count) {
            texture_list_send();
            if (texture_list_half_sent == 0) {
                if (*texture_list_next.words == 0) {
                    texture_list_next.words = 0;
                }
                texture_list_refresh_next = texture_list_next.words;
                if (--texture_list_refresh_count == 0) {
                    texture_list_next.words = 0;
                }
            }
        } else if (*texture_list_next.words == 0) {
            if (texture_list_set) {
                texture_list_refresh();
            } else {
                texture_list_next.words = 0;
            }
        } else {
            texture_list_send();
        }
        for (i = 0; i < 5000; i++) {
            square = i * i;
        }
    }
}

const u32 *texture_list_position(void)
{
    return texture_list_next.words;
}

s32 texture_list_sent_count(void)
{
    if (texture_list_set == 0) {
        return texture_list_next.words - texture_list_first;
    }
    return (texture_list_next.words - texture_list_first) / 3;
}

s32 texture_list_sort(TextureLoad *list)
{
    s32 left;
    s32 count;
    s32 last;
    s32 swap;
    TextureLoad *entry;
    TextureLoad *largest;

    left = 0;
    for (entry = list; entry->source; entry++) {
        left++;
    }
    for (count = left; left > 0; left--) {
        largest = list;
        last = left - 1;
        for (entry = list + last; entry > list; entry--) {
            if (entry->size > largest->size)
                largest = entry;
        }
        if (list != largest) {
            swap = list->source;
            list->source = largest->source;
            largest->source = swap;
            swap = list->place;
            list->place = largest->place;
            largest->place = swap;
            swap = list->size;
            list->size = largest->size;
            largest->size = swap;
        }
        list++;
    }
    return count;
}

void texture_list_prepare(u32 set)
{
    s32 count;
    void **entry;

    if (set <= SET_MASK) {
        if ((s32)set > 0) {
            if (texture_lists[set]) {
                texture_list_counts[set] = texture_list_sort(texture_lists[set]);
            } else {
                texture_list_counts[set] = 0;
            }
        } else {
            texture_list_select_bank();
            count = 0;
            for (entry = texture_lists[0]; *entry; entry++) {
                count++;
            }
            texture_list_counts[0] = count;
        }
    }
}

s32 texture_list_current(void)
{
    return texture_list_set;
}

void texture_list_init(void)
{
    texture_list_clear();
    texture_list_refresh_next = 0;
}
