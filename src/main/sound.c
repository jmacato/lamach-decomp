#include "translate.h"
#include "special.h"
#include "task.h"
#include "game.h"
#include "audit.h"
#include "settings.h"
#include "coin.h"
#include "player.h"
#include "render.h"
#include "sound.h"
#include "text.h"

typedef struct {
    s32 command;
    u16 channel;
    u16 spare;
} Sound;

typedef struct {
    Task task;
    s32 sound;
    u16 wait;
} WaitingSound;

#define UNPACK_BUSY 1
#define ROM_KEY 0x4D33
#define UNPACK_TIME_LIMIT 115
#define WARNING_TIME 300

extern void text_transparent_set(s32);

const Sound sound_table[] = {
#include "assets/000CD970.inc"
};

void sound_stop(s32 sound)
{
    s32 channel = sound_table[sound].channel;
    s32 command = COMMAND_STOP;

    sound_command((channel & 127) | command);
}

void sound_fade_out(s32 frames)
{
    sound_command((frames & 127) | COMMAND_FADE_OUT);
}

void sound_stop_music(void)
{
    sound_command(COMMAND_STOP_MUSIC);
}

void sound_stop_effects(void)
{
    sound_command(COMMAND_STOP_EFFECTS);
}

void sound_stop_voices(void)
{
    sound_command(COMMAND_STOP_VOICES);
}

void sound_stop_all(void)
{
    sound_command(COMMAND_STOP_ALL);
}

void sound_play_page_31(void)
{
    sound_command(COMMAND_PLAY_PAGE_31);
}

void sound_play_music(s32 sound)
{
    s32 command;

    if (game_state != GAME_ATTRACT || game_settings.sound) {
        command = sound_table[sound].command;
        if (command)
            sound_command(command);
    }
}

/* The sounds of coins and new players also play while the game shows its advertising without sound. */
void sound_play(s32 sound)
{
    s32 command;

    if (game_state != GAME_ATTRACT || game_settings.sound
        || sound == SE_PLAYER_JOIN || sound == SE_COIN || sound == SE_CREDIT || sound == SE_COIN_2) {
        command = sound_table[sound].command;
        if (command)
            sound_command(command);
    }
}

void sound_wait_run(WaitingSound *sound)
{
    if (sound->wait == 0 || (game_flags & GAME_END_EFFECTS)) {
        sound_play(sound->sound);
        task_delete(sound);
    } else {
        sound->wait--;
    }
}

void sound_play_two(s32 sound, s32 next, u16 wait)
{
    WaitingSound *waiting;

    sound_play(sound);
    waiting = (WaitingSound *)task_create_last(sizeof(WaitingSound), sound_wait_run);
    if (waiting) {
        waiting->sound = next;
        waiting->wait = wait;
    }
}

void tile_unpack_init(void)
{
    store_le(0, UNPACK_RESET);
}

void tile_unpack(const u16 *packed, u32 packed_size, u32 *out, u32 size)
{
    u32 i;
    u32 *port;
    u32 value;
    union {
        u32 word;
        u16 half[2];
    } pair;
    Time start;
    Time time;

    port = UNPACK_INPUT;
    for (i = 0; i < packed_size; i += 2) {
        value = *packed++;
        store_le(value, port);
        port++;
    }

    store_le(0, UNPACK_START);
    store_le(ROM_KEY, UNPACK_KEY);
    value = load_le(UNPACK_OUTPUT);
    start = clock_now;

    for (i = 0; i < size;) {
        if (!(load_le(UNPACK_STATUS) & UNPACK_BUSY)) {
            value = load_le(UNPACK_OUTPUT);
            if (i & 2) {
                pair.half[1] = value;
                store_le(pair.word, out);
                out++;
            } else {
                pair.half[0] = value;
            }
            i += 2;
        } else {
            time = time_subtract(clock_now, start);
            if (time.low > UNPACK_TIME_LIMIT)
                break;
        }
    }
}

void japan_warning_show(void)
{
    s32 frames;
    s32 coins;

    if (game_country == JAPAN) {
        text_locate(11, 15);
        text_print(
            "             W A R N I N G\n\n\n"
            " THIS GAME IS TO BE USED ONLY IN JAPAN.\n\n"
            "    EXPORT,SALES,DISTRIBUTION AND/OR\n\n"
            "    OPERATION OUTSIDE THIS AREA MAY\n\n"
            "CONSTITUTE A VIOLATION OF INTERNATIONAL\n\n"
            "  LAWS ON COPYRIGHTS AND/OR INDUSTRIAL\n\n"
            "    PROPERTY RIGHTS AND SUBJECT THE\n\n"
            " VIOLATING PARTY TO LEGAL PROCEEDINGS.\n\n"
            "         SEGA ENTERPRISES,LTD.\n\n"
        );
        text_transparent_set(0);
        frames = WARNING_TIME - 1;
        do {
            frame_wait();
            coins = coin_event;
            if (coins)
                coin_sound_play(coins);
            coin_event = 0;
        } while (frames-- > 0);
        text_clear();
        text_transparent_set(1);
    }
}
