#include "translate.h"
#include "enemy.h"
#include "fast_sqrt.h"
#include "camera.h"
#include "player.h"
#include "task.h"
#include "heap.h"
#include "game.h"
#include "ai.h"
#include "civilian.h"
#include "draw.h"
#include "effect.h"
#include "ground.h"
#include "layer.h"
#include "render.h"
#include "screen.h"
#include "settings.h"
#include "shot.h"
#include "sound.h"
#include "stage.h"
#include "vector.h"
#include "matrix.h"

/* BURST_SMALL is added to BURST_1 or BURST_2. */
enum {
    BURST_1 = 1,
    BURST_2 = 2,
    BURST_3 = 3,
    BURST_SMALL = 10
};

enum {
    BURST_TRAIL_FRAMES = 40,
    BURST_FLASH_FRAMES = 14,
    HITS_TIME = 123,
    HITS_SHOWN_MAX = 50,
    HITS_GAUGE_FIRST = 20,
    HITS_GAUGE_FRAMES = 120,
    SHOT_LIFE = 30
};

/* What a shot hit, from nothing to a kill. The fear of the enemies near it grows with it. */
enum {
    SHOT_HIT_NOTHING = 0,
    SHOT_HIT_GROUND = 1,
    SHOT_HIT_TARGET = 2,
    SHOT_KILLED = 5
};

typedef struct {
    Vec position;
    Vec velocity;
} Particle;

typedef struct {
    Task task;
    Vec position;
    Vec velocity;
    s16 count;
    s16 age;
    s16 life;
    u16 kind;
    Particle *particles;
} Burst;

typedef struct {
    Task task;
    const s32 *models;
    u16 frames;
    u16 spare;
    Vec position;
    Angles rotation;
    Vec velocity;
    Vec drift;
    Vec force;
    f32 speed;
    f32 scale;
    u16 damage;
    s16 life;
    s16 frame;
    s16 player;
} PlayerShot;

typedef struct {
    u16 first;
    u16 count;
} Frames;

typedef struct {
    const s32 *models[2];
    Frames frames[2];
    u16 delay;
    u16 spare;
    s16 speed;
    f32 force;
    u16 damage;
} GunKind;

extern s32 burst_timer;
extern s32 burst2_trails[];
extern s32 burst1_trails[];
extern s32 burst3_trails[];
extern s32 player_gun_ready;
extern s32 player_gun_on;

extern void bullet_mark_create();
extern void spark_hit_create();
extern void armor_hit_create();
extern void hit_ring_create();
extern void ground_hit_create();
extern void hit_puff_create();
extern void water_hit_create();

#define SPREAD(scale) ((random_range(-128, 128) + random_range(-128, 128)) * (scale))

#define ROTATE(angles) \
    if ((angles).y) \
        mat_rotate_y((angles).y); \
    if ((angles).x) \
        mat_rotate_x((angles).x); \
    if ((angles).z) \
        mat_rotate_z((angles).z)

/* The largest angles of an aim, 15 and 19.4 degrees. */
#define AIM_UP_MAX 2731.0
#define AIM_SIDE_MAX 3532.0

const s32 player2_shot_models[] = { 1970, 1971, 1972, 1973, 1974, 1975, 1976, 1977, 1978, 1979, 1980, 1981 };
const s32 player1_shot_models[] = { 1837, 1838, 1839, 1840, 1841, 1842, 1843, 1844, 1845, 1846, 1847, 1848 };
const s32 player_shot_spare_models[] = { 6280 };

void burst_run(Burst *burst)
{
    s32 *trails;
    s32 *flashes;
    s32 trail;
    Particle *particle;
    Particle *end;
    f32 width;

    if ((game_flags & GAME_END_EFFECTS) || burst->life <= 0) {
        if (burst->particles)
            heap_free(burst->particles);
        task_delete(burst);
        return;
    }

    if (!(game_flags & GAME_STOP_EFFECTS)) {
        burst->life--;
        burst->age++;
        VEC_INC(burst->position, burst->velocity);
    }

    trails = 0;
    flashes = 0;
    switch (burst->kind) {
    case BURST_1:
        trails = burst1_trails;
        flashes = hit_burst_1_frames;
        break;
    case BURST_2:
        trails = burst2_trails;
        flashes = burst2_flash_models;
        break;
    case BURST_3:
        trails = burst3_trails;
        break;
    }
    if (trails) {
        if (burst->age >= BURST_TRAIL_FRAMES)
            trail = trails[BURST_TRAIL_FRAMES - 1];
        else
            trail = trails[burst->age];
        if (!(game_flags & GAME_STOP_EFFECTS) && (burst->life & 21) == 21 && burst->count > 2)
            burst->count--;
        end = &burst->particles[burst->count];
        width = (burst->life + 40) * 0.17f / 100.0f;

        mat_push_unit();
        for (particle = burst->particles; particle < end; particle++) {
            f32 x, y, z;
            f32 flat, length;

            mat_push_unit();
            x = -particle->velocity.x;
            y = -particle->velocity.y;
            z = -particle->velocity.z;
            flat = x * x + z * z;
            length = FAST_SQRT(y * y + flat);
            flat = FAST_SQRT(flat);
            translate(&particle->position);
            if (flat > 0.001)
                mat_rotate_y_sin_cos(-x / flat, z / flat);
            if (length > 0.001) {
                mat_rotate_x_sin_cos(y / length, flat / length);
                mat_scale(1.0f, 1.0f, length);
            } else {
                mat_scale(1.0f, 1.0f, 0.1f);
            }
            if (model_limit) {
                mat_scale(width, width, 1.5f);
                node_draw_model(trail, 0, 0);
            }
            mat_pop();

            if (!(game_flags & GAME_STOP_EFFECTS)) {
                VEC_SCALE(particle->velocity, 0.97);
                particle->velocity.y -= gravity;
                VEC_INC(particle->position, particle->velocity);
            }
        }

        if (flashes && burst->age < BURST_FLASH_FRAMES) {
            translate(&burst->position);
            mat_multiply(&camera.heading);
            mat_rotate_x(0x4000);
            mat_scale(25.0f, 25.0f, 25.0f);
            model_draw(flashes[burst->age]);
        }
        mat_pop();
    }
}

void burst_create(Vec *position, Vec *direction, Vec *velocity, Vec *speed, s32 kind)
{
    Burst *burst;
    Particle *particle;
    f32 scale, along;
    Vec way;
    s32 i;

    burst = task_create_before(sizeof(Burst), burst_run, effect_layer_task);
    if (!burst)
        return;
    burst->position.x = position->x - velocity->x;
    burst->position.y = position->y - velocity->y;
    burst->position.z = position->z - velocity->z;
    burst->velocity = *velocity;
    burst->age = 0;
    burst->kind = kind;
    burst->particles = 0;

    switch (kind) {
    case BURST_SMALL + BURST_1:
    case BURST_SMALL + BURST_2:
        burst->kind -= BURST_SMALL;
        burst->count = 5;
        burst->particles = particle = heap_alloc(5 * sizeof(Particle));
        burst_timer = 80;
        scale = 0.015625f;
        if (particle) {
            for (i = 0; i < burst->count; i++, particle++) {
                particle->position = *position;
                particle->velocity.x = SPREAD(scale);
                particle->velocity.y = SPREAD(scale);
                particle->velocity.z = SPREAD(scale);
                particle->velocity.x += speed->x / 2.0f;
                particle->velocity.y += speed->y / 2.0f;
                particle->velocity.z += speed->z / 2.0f;
                VEC_INC(particle->velocity, *velocity);
                VEC_INC(particle->position, particle->velocity);
            }
            burst->life = 60;
        } else {
            burst->life = 0;
        }
        break;

    case BURST_1:
    case BURST_2:
        burst_timer = 80;
        burst->count = 7;
        burst->particles = particle = heap_alloc(7 * sizeof(Particle));
        scale = 0.010416667f;
        way = vec_unit(direction);
        if (particle) {
            for (i = 0; i < burst->count; i++, particle++) {
                particle->position = *position;
                particle->velocity.x = SPREAD(scale);
                particle->velocity.y = SPREAD(scale);
                particle->velocity.z = SPREAD(scale);
                particle->velocity.x += way.x * 6.0f;
                particle->velocity.y += way.y * 0.3 + 3.0;
                particle->velocity.z += way.z * 6.0f;
                VEC_INC(particle->velocity, *velocity);
                VEC_INC(particle->position, particle->velocity);
            }
            burst->life = 90;
        } else {
            burst->life = 0;
        }
        break;

    case BURST_3:
        burst->count = 15;
        burst->particles = particle = heap_alloc(15 * sizeof(Particle));
        scale = 0.0078125f;
        way = vec_unit(direction);
        VEC_SCALE(way, 2.0f);
        along = vec_dot(&way, speed) * -2.0f + 0.5;
        way.x += along * speed->x;
        way.y += along * speed->y;
        way.z += along * speed->z;
        if (particle) {
            for (i = 0; i < burst->count; i++, particle++) {
                particle->position = *position;
                particle->velocity.x = SPREAD(scale);
                particle->velocity.y = SPREAD(scale);
                particle->velocity.z = SPREAD(scale);
                VEC_INC(particle->velocity, way);
                VEC_INC_BY(particle->velocity, *velocity, 0.8f);
                VEC_INC(particle->position, particle->velocity);
            }
            burst->life = 40;
        } else {
            burst->life = 0;
        }
        break;

    default:
        burst->life = 0;
        break;
    }
}

void hit_effect_dust1(Vec *position, Vec *direction, Vec *velocity, Vec *normal, f32 size)
{
    ground_hit_create(position, direction, velocity, normal, size);
    sound_play(SE_HIT_DUST_1);
}

void hit_effect_dust2(Vec *position, Vec *direction, Vec *velocity, Vec *normal, f32 size)
{
    ground_hit_create(position, direction, velocity, normal, size);
    sound_play(SE_HIT_DUST_2);
}

void hit_effect_dust3(Vec *position, Vec *direction, Vec *velocity, Vec *normal, f32 size)
{
    ground_hit_create(position, direction, velocity, normal, size);
    sound_play(SE_HIT_DUST_3);
}

void hit_effect_metal(Vec *position, Vec *direction, Vec *velocity, Vec *normal, f32 size)
{
    hit_ring_create(position, direction, velocity, normal, size);
    sound_play(SE_HIT_METAL);
}

void hit_effect_dust4(Vec *position, Vec *direction, Vec *velocity, Vec *normal, f32 size)
{
    if (stage_number == STAGE_VALLEY_OF_FIRE) {
        armor_hit_create(position, direction, velocity, normal, size);
        sound_play(SE_ENEMY_HIT);
    } else {
        ground_hit_create(position, direction, velocity, normal, size);
        sound_play(SE_HIT_DUST_4);
    }
}

void hit_effect_puff(Vec *position, Vec *direction, Vec *velocity, Vec *normal, f32 size)
{
    hit_puff_create(position, direction, velocity, normal, size);
    sound_play(SE_HIT_PUFF);
}

void hit_effect_water(Vec *position, Vec *direction, Vec *velocity, Vec *normal, f32 size)
{
    water_hit_create(position, direction, velocity, normal, size);
    sound_play(SE_HIT_WATER);
}

void hit_effect_prop(Vec *position, Vec *direction, Vec *velocity, Vec *normal, f32 size)
{
    spark_hit_create(position, direction, velocity, normal, size);
    sound_play(SE_HIT_SPARK);
}

void hit_effect_silent(Vec *position, Vec *direction, Vec *velocity, Vec *normal, f32 size)
{
    ground_hit_create(position, direction, velocity, normal, size);
}

void (*const hit_effects[16])(Vec *, Vec *, Vec *, Vec *, f32) = {
    0,
    hit_effect_dust1,
    hit_effect_dust2,
    hit_effect_dust3,
    hit_effect_metal,
    hit_effect_dust4,
    hit_effect_puff,
    hit_effect_water,
    hit_effect_prop,
    hit_effect_silent,
};

void hit_effect_create(Vec *position, Vec *direction, Vec *velocity, Vec *normal, f32 size, s32 surface)
{
    f32 distance;

    distance = FAST_SQRT((position->x - camera.position.x) * (position->x - camera.position.x)
        + (position->y - camera.position.y) * (position->y - camera.position.y)
        + (position->z - camera.position.z) * (position->z - camera.position.z));
    if (active_player_count > 1)
        size *= 0.7;
    if (hit_effects[surface & 15])
        hit_effects[surface & 15](position, direction, velocity, normal, size);
}

void hit_effect_metal_create(Vec *position, Vec *direction, Vec *velocity, Vec *normal, f32 size)
{
    hit_effect_metal(position, direction, velocity, normal, size);
}

void player_shot_draw(PlayerShot *shot)
{
    mat_push_unit();
    TRANSLATE(shot->position);
    ROTATE(shot->rotation);
    mat_translate(0.0f, 0.0f, 30.0f);
    mat_scale(1.3f, 1.3f, shot->scale * 3.8);
    model_draw(shot->models[shot->frame]);
    mat_pop();
}

void player_shot_run(PlayerShot *shot)
{
    Vec step;
    Vec move;
    Vec normal;
    Vec ground_normal;
    Vec unused;
    f32 fraction;
    Vehicle *solid;
    Actor *target;
    s32 result;
    s32 surface;
    f32 distance;
    f32 range;
    Enemy *actor;
    Enemy *victim;
    f32 power;
    struct { s16 life; } end;

    result = SHOT_HIT_NOTHING;
    if ((game_flags & GAME_END_EFFECTS) || shot->life <= 0) {
        task_delete(shot);
        return;
    }

    if (game_flags & GAME_STOP_EFFECTS) {
        VEC_DEC(shot->position, shot->drift);
    } else {
        shot->life--;
        if (game_flags & GAME_HIDE_EFFECTS)
            return;
        if (shot->frame < shot->frames - 1)
            shot->frame++;
        if (shot->scale < 3.0f) {
            shot->scale *= 1.05;
            shot->speed *= 1.2;
            VEC_SCALE(shot->velocity, 1.2);
        }

        move = shot->velocity;
        VEC_INC(move, shot->drift);
        surface = ground_hit_line(&shot->position, &move, &fraction, &ground_normal, &solid, FACES_FOR_SHOTS);
        if (surface) {
            result = SHOT_HIT_GROUND;
            VEC_SCALE(move, fraction);
            VEC_MUL(step, shot->velocity, fraction);
        } else {
            step = shot->velocity;
        }

        distance = player_bullet_hit(&shot->position, &move, &shot->force, &normal,
            shot->damage, shot->player, &target);
        if (distance >= 0.0f) {
            end.life = 0;
            result = SHOT_HIT_TARGET;
            shot->life = end.life;
            shot->position.x += distance * step.x;
            shot->position.y += distance * step.y;
            shot->position.z += distance * step.z;
            if (target) {
                last_hit_position = shot->position;
                if (target->kind == ACTOR_ENEMY || target->kind == ACTOR_CIVILIAN) {
                    camera_target_hit(target->id);
                    victim = (Enemy *)target;
                    power = (shot->damage + 1) / 2;
                    normal.x = power * normal.x;
                    normal.y = power * normal.y;
                    normal.z = power * normal.z;
                    if (victim->kind == ACTOR_ENEMY)
                        spark_shower_create(&shot->position, &shot->velocity, &victim->velocity, &normal,
                            victim->life, shot->player);
                    if (((Enemy *)target)->life <= 0)
                        result = SHOT_KILLED;
                } else if (target->kind != ACTOR_BOSS) {
                    if (target->kind == ACTOR_PROP)
                        hit_effect_prop(&shot->position, &step, &target->velocity, &normal, 0.5f);
                }
            }
            if (result > SHOT_HIT_NOTHING) {
                range = result * 100 * result;
                for (actor = enemy_list; actor; actor = actor->older) {
                    if (!(actor->state & FIGHTER_DEAD)) {
                        distance = vec_distance_squared(&shot->position, &actor->center);
                        if (distance < range) {
                            actor->fear += 400;
                        } else if (distance < range * 4.0f) {
                            actor->fear += 100;
                            actor->angry += 50;
                        }
                    }
                }
            }
            player_shot_draw(shot);
            return;
        }

        if (surface) {
            shot->life = 0;
            VEC_INC(shot->position, step);
            if (solid->health < 0x7FFF) {
                solid->health -= shot->damage;
                player_hits_keep(shot->player);
            }
            solid->player = shot->player;
            hit_effect_create(&shot->position, &shot->velocity, &solid->velocity, &ground_normal, 1.0f, surface);
            if (solid->movement == 0) {
                bullet_mark_create(&shot->position, &ground_normal, 1.2f, surface);
                last_hit_position = shot->position;
            }
            if (result > SHOT_HIT_NOTHING) {
                for (actor = enemy_list; actor; actor = actor->older) {
                    if (!(actor->state & FIGHTER_DEAD)) {
                        distance = vec_distance_squared(&shot->position, &actor->center);
                        if (distance < 20.0f * 20.0f) {
                            actor->fear += 600;
                        } else if (distance < 45.0f * 45.0f) {
                            actor->fear += 150;
                            actor->angry += 100;
                        } else if (distance < 60.0f * 60.0f) {
                            actor->angry += 50;
                        }
                    }
                }
                for (actor = civilian_list; actor; actor = actor->older) {
                    if (!(actor->state & FIGHTER_DEAD)) {
                        if (vec_distance_squared(&shot->position, &actor->center) < 80.0f * 80.0f) {
                            actor->fear += 300;
                            actor->angry += result * 30;
                            actor->aim = shot->position;
                        }
                    }
                }
            }
            player_shot_draw(shot);
            return;
        }
        VEC_INC(shot->position, shot->velocity);
    }
    player_shot_draw(shot);
    VEC_INC(shot->position, shot->drift);
}

GunKind player_gun_kinds[] = {
    { { player1_shot_models, player2_shot_models }, { { 0, 12 }, { 0, 12 } }, 6, 6, 20, 1.4f, 2 },
};

void player_shot_create(Vec *position, Vec *velocity, Angles *rotation, Vec *force, f32 speed,
    s32 kind, s32 idle, s32 player)
{
    PlayerShot *shot;
    Enemy *target;
    GunKind *kinds;
    Vec unused;

    shot = task_create_after(sizeof(PlayerShot), player_shot_run, civilian_task_place);
    if (shot) {
        shot->drift = vec_zero;
        target = enemy_find(camera.target);
        if (target) {
            VEC_INC(shot->drift, target->velocity);
        } else if (camera_path_velocity) {
            VEC_INC(shot->drift, *camera_path_velocity);
        }
        shot->position = *position;
        shot->velocity = *velocity;
        shot->force = *force;
        kinds = player_gun_kinds;
        shot->damage = kinds[kind].damage;
        shot->models = kinds[kind].models[player];
        shot->frames = kinds[kind].frames[player].count;
        shot->rotation.x = rotation->x;
        shot->rotation.y = rotation->y;
        shot->rotation.z = rotation->z;
        shot->life = SHOT_LIFE;
        shot->frame = 0;
        shot->scale = 1.0f;
        shot->speed = speed;
        shot->player = player;
        shot->spare = 0;
        if (player)
            sound_play(SE_GUN_SHOT_2);
        else
            sound_play(SE_GUN_SHOT_1);
    }
}

static const f32 player_gun_scale = 1.0f;

s32 player_sight_models[][8] = {
    { 1836, 0, 0, 0, 0, 0, 0, 0 },
    { 1969, 0, 0, 0, 0, 0, 0, 0 },
};
s32 player_hits_gauge_models[][120] = {
    {
        1716, 1717, 1718, 1719, 1720, 1721, 1722, 1723, 1724, 1725, 1726, 1727, 1728, 1729, 1730,
        1731, 1732, 1733, 1734, 1735, 1736, 1737, 1738, 1739, 1740, 1741, 1742, 1743, 1744, 1745,
        1746, 1747, 1748, 1749, 1750, 1751, 1752, 1753, 1754, 1755, 1755, 1756, 1757, 1759, 1760,
        1761, 1762, 1763, 1764, 1765, 1767, 1768, 1769, 1770, 1771, 1772, 1773, 1774, 1775, 1776,
        1777, 1778, 1779, 1780, 1781, 1782, 1783, 1784, 1785, 1786, 1787, 1788, 1788, 1790, 1791,
        1792, 1793, 1794, 1795, 1796, 1797, 1798, 1799, 1800, 1801, 1802, 1803, 1804, 1805, 1806,
        1807, 1808, 1809, 1810, 1811, 1812, 1813, 1814, 1815, 1816, 1816, 1817, 1817, 1822, 1822,
        1823, 1823, 1824, 1825, 1826, 1827, 1828, 1829, 1830, 1831, 1832, 1833, 1834, 1835, 0,
    },
    {
        1849, 1850, 1851, 1852, 1853, 1854, 1855, 1856, 1857, 1858, 1859, 1860, 1861, 1862, 1863,
        1864, 1865, 1866, 1867, 1868, 1869, 1870, 1871, 1872, 1873, 1874, 1875, 1876, 1877, 1878,
        1879, 1880, 1881, 1882, 1883, 1884, 1885, 1886, 1887, 1888, 1888, 1889, 1890, 1892, 1893,
        1894, 1895, 1896, 1897, 1898, 1900, 1901, 1902, 1903, 1904, 1905, 1906, 1907, 1908, 1909,
        1910, 1911, 1912, 1913, 1914, 1915, 1916, 1917, 1918, 1919, 1920, 1921, 1921, 1923, 1924,
        1925, 1926, 1927, 1928, 1929, 1930, 1931, 1932, 1933, 1934, 1935, 1936, 1937, 1938, 1939,
        1940, 1941, 1942, 1943, 1944, 1945, 1946, 1947, 1948, 1949, 1949, 1950, 1950, 1955, 1955,
        1956, 1956, 1957, 1958, 1959, 1960, 1961, 1962, 1963, 1964, 1965, 1966, 1967, 1968, 0,
    },
};
s32 player_hits_number_models[] = {
    4341, 4342, 4343, 4344, 4345, 4346, 4347, 4348, 4349, 4350, 4351, 4352, 4353, 4354, 4355, 4356,
    4357, 4358, 4359, 4360, 4361, 4362, 4363, 4364, 4365, 4366, 4367, 4368, 4369, 4370, 4371, 4372,
    4373, 4374, 4375, 4376, 4377, 4378, 4379, 4380, 4381, 4382, 4383, 4384, 4385, 4386, 4387, 4388,
    4389, 4390,
};

void player_sight_draw(Gun *gun)
{
    Vec unused[2];
    s32 angle;
    s32 value;
    u32 hits;
    s32 frame;

    gun->time++;
    SELECT_LAYER(overlay_layer);
    if (sight_room > 2) {
        mat_push_unit();
        if ((angle = -player_aim[gun->player].y) != 0)
            mat_rotate_y(angle);
        if ((angle = player_aim[gun->player].x) != 0)
            mat_rotate_x(angle);
        mat_translate(0.0f, 0.0f, 120.0f);
        mat_scale(0.7f, 0.7f, 0.7f);
        model_draw(player_sight_models[gun->player][0]);

        if (gun->hits) {
            mat_push();
            value = gun->hits;
            if (value < 1)
                value = 1;
            hits = value;
            if (hits > HITS_SHOWN_MAX)
                hits = HITS_SHOWN_MAX;
            mat_push();
            mat_translate(8.424f, -7.844f, 0.0f);
            model_draw(player_hits_number_models[hits - 1]);
            mat_pop();

            value = HITS_TIME + 4 - gun->timer;
            if (value < HITS_GAUGE_FIRST)
                value = HITS_GAUGE_FIRST;
            frame = value;
            if (frame < HITS_GAUGE_FRAMES)
                model_draw(player_hits_gauge_models[gun->player][frame]);
            mat_pop();
        }
        mat_pop();
    }
    sight_room -= 3;
    sight_count += 3;
    SELECT_LAYER(world_layer);
}

s32 player_gun_enabled(void)
{
    return player_gun_on;
}

void player_gun_enable(s32 on)
{
    if (on)
        player_gun_on = 1;
    else
        player_gun_on = 0;
}

void player_gun_ready_set(s32 on)
{
    if (on)
        player_gun_ready = 1;
    else
        player_gun_ready = 0;
}

void player_gun_reset(Gun *gun)
{
    if (gun) {
        gun->hits = 0;
        gun->delay = 0;
        gun->fired = 0;
        gun->idle = 0;
        gun->time = 0;
    }
}

void player_gun_init(Gun *gun)
{
    if (gun) {
        gun->kind = 0;
        player_gun_reset(gun);
    }
}

void player_gun_fire(Gun *gun)
{
    Vec velocity, force;
    f32 push;

    if (gun->delay > 0) {
        gun->delay--;
        if (fire_held[gun->player] == 0)
            gun->fired = 0;
    } else if (fire_held[gun->player] && player_gun_on) {
        mat_push_unit();
        ROTATE(gun->rotation);
        velocity.x = 0.0f;
        velocity.y = 0.0f;
        velocity.z = player_gun_kinds[gun->kind].speed;
        mat_apply(velocity, &velocity);
        mat_pop();

        push = player_gun_kinds[gun->kind].force;
        force.x = push * velocity.x;
        force.y = push * velocity.y;
        force.z = push * velocity.z;
        force.y = push;
        player_shot_create(&gun->position, &velocity, &gun->rotation, &force,
            player_gun_kinds[gun->kind].speed, gun->kind, gun->idle, gun->player);

        gun->delay = player_gun_kinds[gun->kind].delay;
        gun_fired_timer = 9;
        gun->fired = 1;
        gun->idle = 0;
        if (gun->timer > 0 && gun->timer < gun->delay)
            gun->timer = gun->delay;
    } else {
        gun->idle++;
    }
}

void player_gun_run(Gun *gun)
{
    Vec angles;
    Vec unused[2];
    s32 angle;

    if (!(game_flags & GAME_HIDE_PLAYERS)) {
        if (!(game_flags & GAME_STOP_PLAYERS)) {
            gun->position.x = player_position.x;
            gun->position.y = player_position.y - 1.0f;
            gun->position.z = player_position.z;

            mat_push_unit();
            ROTATE(player_angles);
            if ((angle = -player_aim[gun->player].y * camera.zoom) != 0)
                mat_rotate_y(angle);
            if ((angle = player_aim[gun->player].x * camera.zoom) != 0)
                mat_rotate_x(angle);
            mat_to_yxz_radians(0, &angles);
            gun->rotation.x = TO_ANGLE(angles.x);
            gun->rotation.y = TO_ANGLE(angles.y);
            gun->rotation.z = TO_ANGLE(angles.z);
            mat_pop();

            if (player_gun_on && fire_held[gun->player] && game_settings.gun_action)
                shaker_requests[gun->player] = 1;
            player_gun_fire(gun);

            if (gun->timer > 0) {
                gun->timer--;
                if (stage_end_flags & STAGE_DECIDED)
                    gun->timer = 0;
                if (gun->timer <= 0) {
                    if (gun->hits > 1)
                        combo_job_create(gun->player, gun->hits, 1);
                    gun->hits = 0;
                }
            } else {
                gun->hits = 0;
            }
        }
        if (!(players[gun->player].flags & PLAYER_OUT) && screen_display_on)
            player_sight_draw(gun);
    }
}

Gun *player_gun_create(s32 player)
{
    Gun *gun;

    gun = task_create_after(sizeof(Gun), player_gun_run, enemy_task_place);
    if (gun) {
        gun->player = player;
        gun->position = player_position;
        gun->rotation.x = player_angles.x;
        gun->rotation.y = player_angles.y;
        gun->rotation.z = player_angles.z;
        gun->hits = 0;
        gun->fired = 0;
        gun->timer = 0;
        gun->idle = 0;
        gun->kind = 0;
        gun->spare1 = 0;
        gun->spare2 = 0;
        player_gun_init(gun);
    }
    return gun;
}

void player_gun_demo_run(Gun *gun)
{
    Vec angles;
    Vec unused;
    s32 x, y;
    s32 up, side;

    if (!(game_flags & GAME_HIDE_PLAYERS)) {
        if (!(game_flags & GAME_STOP_PLAYERS)) {
            gun->position.x = player_position.x;
            gun->position.y = player_position.y - 1.0f;
            gun->position.z = player_position.z;

            auto_aim_update(&x, &y, gun->player);
            player_aim[gun->player].x = (x - 128) / 128.0 * AIM_UP_MAX;
            player_aim[gun->player].y = (y - 128) / 128.0 * AIM_SIDE_MAX;
            side = -player_aim[gun->player].y * camera.zoom;
            up = player_aim[gun->player].x * camera.zoom;

            mat_push_unit();
            ROTATE(player_angles);
            if (side)
                mat_rotate_y(side);
            if (up)
                mat_rotate_x(up);
            mat_to_yxz_radians(0, &angles);
            gun->rotation.x = TO_ANGLE(angles.x);
            gun->rotation.y = TO_ANGLE(angles.y);
            gun->rotation.z = TO_ANGLE(angles.z);
            mat_pop();

            fire_held[gun->player] = 1;
            if (gun->timer > 0)
                gun->timer--;
            else
                gun->hits = 0;
            player_gun_fire(gun);
        }
        player_sight_draw(gun);
    }
}

Gun *player_gun_demo_create(s32 player)
{
    Gun *gun;

    gun = task_create_after(sizeof(Gun), player_gun_demo_run, enemy_task_place);
    if (gun) {
        gun->player = player;
        gun->position = player_position;
        gun->rotation.x = player_angles.x;
        gun->rotation.y = player_angles.y;
        gun->rotation.z = player_angles.z;
        gun->hits = 0;
        gun->fired = 0;
        gun->timer = 0;
        gun->idle = 0;
        gun->kind = 0;
        gun->spare1 = 0;
        gun->spare2 = 0;
        player_gun_init(gun);
        auto_aim_reset();
    }
    return gun;
}

void player_hits_keep(s32 player)
{
    Gun *gun;

    if (player >= 0 && player < 2 && players[player].weapon) {
        gun = players[player].weapon;
        if (gun->hits == 0)
            gun->hits = 1;
        gun->timer = HITS_TIME;
    }
}

void player_hits_add(s32 player)
{
    Gun *gun;

    if (player >= 0 && player < 2) {
        gun = players[player].weapon;
        if (gun) {
            gun->hits++;
            if (players[player].max_chain < gun->hits)
                players[player].max_chain = gun->hits;
        }
    }
}

s32 player_hits_get(s32 player)
{
    Gun *gun;

    if (player >= 0 && player < 2 && players[player].weapon) {
        gun = players[player].weapon;
        if (gun->hits <= 0)
            return 1;
        return gun->hits;
    }
    return 0;
}
