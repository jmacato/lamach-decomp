#ifndef PATH_H
#define PATH_H
/* The motions of models and the paths of the camera, as the data ROM holds them. */

#include "types.h"
#include "light.h"

/*
 * A motion moves one or more objects. Its words are the number of objects, the frames, the loop and the rate.
 * For each object follow its flags (s16) and 0 (s16), then the tracks: the angles x, y, z (s16), the position x, y, z
 * (f32) and, with TRACK_HAS_SCALE, the scale x, y, z (f32).
 * A track has one value for each frame, or one value for all frames if its flag is set.
 */
typedef u32 MotionData;

enum {
    TRACK_ONE_ANGLE_Z = 0x10,
    TRACK_ONE_ANGLE_Y = 0x20,
    TRACK_ONE_ANGLE_X = 0x40,
    TRACK_ONE_PLACE_Z = 0x80,
    TRACK_ONE_PLACE_Y = 0x100,
    TRACK_ONE_PLACE_X = 0x200,
    TRACK_ONE_SCALE_Z = 0x400,
    TRACK_ONE_SCALE_Y = 0x800,
    TRACK_ONE_SCALE_X = 0x1000,
    TRACK_HAS_SCALE = 0x4000
};

/*
 * The words of a camera path are PATH_FLAGS to PATH_RATE. The tracks follow (f32): the eye x, y, z, the target x, y,
 * z, the roll and the zoom. The flags tell if the last two have them.
 */
typedef u32 CameraPath;

enum { PATH_FLAGS, PATH_END, PATH_LOOP, PATH_RATE };

#define PATH_MAGIC 0xFFFFFFF0
#define PATH_HAS_ROLL 1
#define PATH_HAS_ZOOM 2

typedef void (*Hook)(s32 model, Vec *position, Angles *rotation, f32 time);

/* Each gives the time of the next frame. */
extern f32 motion_draw_models(const s32 *models, const MotionData *motion, f32 time, f32 speed);
extern f32 motion_draw_models_hooked(const s32 *models, const MotionData *motion, f32 time, f32 speed, Hook *hooks);
extern f32 motion_read_object(const MotionData *motion, f32 time, f32 speed, Vec *position, Angles16 *angles,
                              Vec *scale);
extern f32 motion_read_object_smooth(const MotionData *motion, f32 time, f32 speed, Vec *position, Angles16 *angles,
                                     Vec *scale);
extern f32 path_read_view(const CameraPath *path, f32 time, f32 speed, Vec *eye, Vec *target, f32 *roll, f32 *zoom);

extern Vec *path_target;
extern Vec *path_eye;

extern void fog_reset(void);
extern void fog_run(const Fog *fogs, const Vec *eye, const Vec *direction);
extern void fog_blend_start(f32 seconds);
#endif
