#include "translate.h"
#include "camera.h"
#include "shot.h"
#include "sound.h"

/* A sound with a higher number is heard from farther away. */

void explosion_sound_play(Vec *position)
{
    f32 x, z;
    f64 distance;

    x = position->x - camera.position.x;
    z = position->z - camera.position.z;
    distance = square_root(x * x + z * z);
    if (distance < 40.0) {
        sound_play(SE_BLAST_7);
        sound_play(SE_BLAST_8);
        sound_play(SE_BLAST_9);
    }
    if (distance < 70.0)
        sound_play(SE_BLAST_1);
    if (distance < 90.0)
        sound_play(SE_BLAST_2);
    if (distance < 120.0) {
        sound_play(SE_BLAST_3);
        sound_play(SE_BLAST_4);
        sound_play(SE_BLAST_5);
        return;
    }
    if (distance < 140.0)
        sound_play(SE_BLAST_6);
    if (distance < 220.0)
        sound_play(SE_BLAST_7);
    if (distance < 320.0)
        sound_play(SE_BLAST_8);
    sound_play(SE_BLAST_9);
    sound_play(SE_BLAST_10);
}
