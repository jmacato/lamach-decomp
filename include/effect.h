#ifndef EFFECT_H
#define EFFECT_H

#include "types.h"
#include "task.h"

/* The flipbooks of flipbook_kinds. A SLOW kind shows each frame two times. */
enum {
    FLIPBOOK_BURST2_FLASH,
    FLIPBOOK_HIT_BURST_1,
    FLIPBOOK_BIG_BLAST,
    FLIPBOOK_EXPLOSION,
    FLIPBOOK_DEBRIS_BLAST,
    FLIPBOOK_EXPLOSION_FIRE,
    FLIPBOOK_EXPLOSION_FLASH,
    FLIPBOOK_WRECK_SPARK,
    FLIPBOOK_STEP_DUST,
    FLIPBOOK_DUST_HIT,
    FLIPBOOK_BOSS_FIRE,
    FLIPBOOK_MOVE_DUST_1 = 12,
    FLIPBOOK_MOVE_DUST_2,
    FLIPBOOK_MOVE_DUST_3,
    FLIPBOOK_GROUND_HIT_TOP = 16,
    FLIPBOOK_GROUND_HIT_1,
    FLIPBOOK_GROUND_HIT_2,
    FLIPBOOK_GROUND_HIT_3,
    FLIPBOOK_GROUND_HIT_BASE,
    FLIPBOOK_GROUND_HIT_LOW,
    FLIPBOOK_GROUND_HIT_RISE,
    FLIPBOOK_FIRE_CLOUD = 25,
    FLIPBOOK_BIG_BLAST_CLOUD,
    FLIPBOOK_GROUND_HIT_FLASH,
    FLIPBOOK_BOSS_BLAST,
    FLIPBOOK_GROUND_HIT_1_FAST,
    FLIPBOOK_GROUND_HIT_2_FAST,
    FLIPBOOK_GROUND_HIT_3_FAST,
    FLIPBOOK_GROUND_HIT_LOW_FAST,
    FLIPBOOK_GROUND_HIT_BASE_FAST,
    FLIPBOOK_SMOKE_CLOUD,
    FLIPBOOK_MISSILE_BURST,
    FLIPBOOK_WATER_SPRAY_1,
    FLIPBOOK_WATER_SPRAY_2,
    FLIPBOOK_WATER_SPRAY_3,
    FLIPBOOK_WATER_BLAST_1,
    FLIPBOOK_WATER_BLAST_2,
    FLIPBOOK_WATER_BLAST_3,
    FLIPBOOK_WATER_MIST,
    FLIPBOOK_PROP_BLAST = 44,
    FLIPBOOK_PROP_BLAST_SMOKE,
    FLIPBOOK_SPARK_HIT = 48,
    FLIPBOOK_METAL_HIT,
    FLIPBOOK_WATER_HIT_SPLASH,
    FLIPBOOK_WATER_HIT_FOAM,
    FLIPBOOK_THIN_SMOKE = 53,
    FLIPBOOK_PROP_BLAST_SMOKE_FAST,
    FLIPBOOK_GROUND_HIT_DUST,
    FLIPBOOK_GROUND_HIT_FAR_CLOUD,
    FLIPBOOK_GROUND_HIT_NEAR,
    FLIPBOOK_GROUND_HIT_FAR_GLOW,
    FLIPBOOK_SOFT_HIT,
    FLIPBOOK_WATER_WAKE = 61,
    FLIPBOOK_WATER_WAKE_FOAM,
    FLIPBOOK_WATER_LEAVE_SPLASH,
    FLIPBOOK_WATER_ENTER_SPLASH,
    FLIPBOOK_WATER_HIT_LATE_FOAM,
    FLIPBOOK_SPARK_FLASH = 68,
    FLIPBOOK_WATER_STREAM,
    FLIPBOOK_MOVIE_EXPLOSION,
    FLIPBOOK_BEAM_RING,
    FLIPBOOK_BEAM,
    FLIPBOOK_BEAM_CORE,
    FLIPBOOK_GROUND_SMOKE = 75,
    FLIPBOOK_TOWN_WATER_HIT,
    FLIPBOOK_UNDER_WATER,
    FLIPBOOK_FIRE_CLOUD_SLOW,
    FLIPBOOK_BIG_BLAST_CLOUD_SLOW
};

typedef struct Rain Rain;

extern const Vec valley_effect_drift;
extern s32 burst2_flash_models[];
extern s32 hit_burst_1_frames[];
extern s32 big_blast_frames[];
extern s32 explosion_frames[];
extern s32 debris_blast_frames[];
extern s32 explosion_fire_frames[];
extern s32 explosion_flash_frames[];
extern s32 wreck_spark_frames[];
extern s32 step_dust_frames[];
extern s32 dust_hit_frames[];
extern s32 move_dust_1_frames[];
extern s32 move_dust_2_frames[];
extern s32 move_dust_3_frames[];
extern s32 ground_hit_top_frames[];
extern s32 ground_hit_1_frames[];
extern s32 ground_hit_2_frames[];
extern s32 ground_hit_3_frames[];
extern s32 ground_hit_base_frames[];
extern s32 ground_hit_low_frames[];
extern s32 ground_hit_rise_frames[];
extern s32 effect_23_frames[];
extern s32 fire_cloud_frames[];
extern s32 big_blast_cloud_frames[];
extern s32 ground_hit_1_fast_frames[];
extern s32 ground_hit_2_fast_frames[];
extern s32 ground_hit_3_fast_frames[];
extern s32 ground_hit_low_fast_frames[];
extern s32 ground_hit_base_fast_frames[];
extern s32 boss_blast_frames[];
extern s32 ground_hit_flash_frames[];
extern s32 smoke_cloud_frames[];
extern s32 water_spray_1_frames[];
extern s32 water_spray_2_frames[];
extern s32 water_spray_3_frames[];
extern s32 water_blast_1_frames[];
extern s32 water_blast_2_frames[];
extern s32 water_blast_3_frames[];
extern s32 water_mist_frames[];
extern s32 prop_blast_frames[];
extern s32 prop_blast_smoke_frames[];
extern s32 effect_47_frames[];
extern s32 spark_hit_frames[];
extern s32 metal_hit_frames[];
extern s32 missile_burst_frames[];
extern s32 water_hit_splash_frames[];
extern s32 water_hit_foam_frames[];
extern s32 water_hit_late_foam_frames[];
extern s32 effect_52_frames[];
extern s32 thin_smoke_frames[];
extern s32 prop_blast_smoke_fast_frames[];
extern s32 ground_hit_dust_frames[];
extern s32 ground_hit_near_frames[];
extern s32 ground_hit_far_cloud_frames[];
extern s32 ground_hit_far_glow_frames[];
extern s32 soft_hit_frames[];
extern s32 water_wake_frames[];
extern s32 water_wake_foam_frames[];
extern s32 water_leave_splash_frames[];
extern s32 water_enter_splash_frames[];
extern s32 effect_67_frames[];
extern s32 spark_flash_frames[];
extern s32 water_stream_frames[];
extern s32 movie_explosion_frames[];
extern s32 beam_ring_frames[];
extern s32 beam_frames[];
extern s32 beam_core_frames[];
extern s32 effect_74_frames[];
extern s32 ground_smoke_frames[];
extern s32 town_water_hit_frames[];
extern s32 under_water_frames[];

extern void spark_shower_create();
extern void explosion_large_create(Vec *place, f32 size);
extern s32 enemy_explosion_update();
extern void fragment_burst_create_up(Vec *place, f32 size);
extern void fragment_burst_create(Vec *place, Vec *direction, f32 size);
extern void smoke_column_create(Vec *place, Vec *normal, f32 size, s16 life);
extern s32 enemy_large_explosion_update();
extern void burning_wreck_create(Vec *place, Angles *rotation, Vec *velocity, s32 model, f32 size);
extern void alcatraz_fragment_burst_create(void);
extern void spark_count_reset(void);

extern void flipbook_create(const Vec *position, const Vec *drift, const Vec *direction, s32 kind, f32 scale);
extern void flipbook_create_at();
extern void explosion_glow_clear(void);
extern void effect_layer_run(void);

extern void debris_create(s32 kind, s32 size, s32 count, Vec *position, Vec *direction, Vec *velocity, f32 force);
extern void debris_create_smoking(Vec *position, Vec *direction, s32 smoke_period, s32 smoke_end, s32 life,
    f32 smoke_size, f32 force);
extern void debris_blow_off_enemy_part();
extern void debris_scatter_boss_part();
extern void debris_scatter_fragment();
extern void debris_scatter_boss_part_slowly();

extern Job *fade_from_black_start(s32 faded_layers, f32 time);
extern Job *fade_to_black_start(s32 faded_layers, f32 time);
extern void light_flash_start(f32 range, f32 time, u16 color);
extern Rain *rain_create();
extern void tracer_create(Vec *position, Vec *velocity);

extern void stage_smoke_create(void);
#endif
