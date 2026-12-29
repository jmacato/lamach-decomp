#ifndef SOUND_DRIVER_H
#define SOUND_DRIVER_H

#include "m68k.h"

ALL_DATA_REGISTERS;
ALL_ADDRESS_REGISTERS;

enum { SLOTS = 32, NOTES = 32, PARTS = 20, PLAYERS = 8, ENGINES = 8, CHANNELS = 16 };

/* The sound data. */

/* A sample. `start`: bit 31 = in the sound RAM, bit 28 = in the upper half of the sample chips. `length`: bit 31 = with a loop. `loop_start`: bit 31 = 16-bit samples. */
typedef struct {
    u32 start;
    u32 length;
    u32 loop_start;
} Sample;

/* The numbers of the first and the last sample come before the samples. */
typedef struct {
    u16 first;
    u16 last;
    Sample samples[1];
} SampleList;

/* The last number, and then the distance of each item from the list. */
typedef struct {
    u16 last;
    u16 offsets[1];
} List;
#define LAST(list) (*(u16 *)(list))

/* A sound of a kit: each key has its own. If there are too many effects, the one with the largest `priority` stops. */
typedef struct {
    s16 sample;
    u8 pitch;
    u8 fine;
    u8 pan;
    u8 send;
    u16 envelope[2];
    u8 priority;
    u8 group;
} Tone;

/* A sound for a range of keys. The last 8 bytes are only in FM voices. */
typedef struct {
    u8 top_key;
    u8 lfo;
    s8 fine;
    s8 shift;
    s16 sample;
    u16 envelope[2];
    u8 depth;
    u8 step_time;
    u16 inputs[2];
    s8 step;
    s8 next_step;
} Layer;
enum { LAYER_SIZE = 10, FM_LAYER_SIZE = 18 };
/* A bit of `depth`: the slot takes the second of its two `inputs`. */
enum { FM_SECOND_INPUT = 8 };
/* A bit of `lfo`. */
enum { LAYER_LFO_RESET = 8 };
/* The value of `next_step` for one interval only. */
enum { FM_STOP = 0x80 };

/* The start of a voice. */
enum { VOICE_KIT = 0xFF, VOICE_FM = 0x80 };

/* A MIDI channel plays on one or more parts. `layer` is the address of the layer or the tone that the part played last. */
typedef struct {
    u8 flags;
    u8 channel;
    u8 voice;
    u8 volume;
    s8 transpose;
    s8 fine;
    u8 pan;
    u8 bend;
    u16 lfo;
    u8 level;
    u8 curve;
    u8 send;
    u8 unused0D[17];
    u16 layer;
} Part;
enum { PART_EFFECT = 1, PART_KIT = 2, PART_FM = 0x10, PART_CHIP_2 = 0x20, PART_PEDAL = 0x40, PART_USED = 0x80, PART_KINDS = 0x1E };
/* `lfo` without the depths of pitch and level, and without the reset bit. */
enum { LFO_RATE_AND_WAVES = 0x7F18, LFO_RESET = 0x80 };

typedef struct {
    s8 volume;
    u8 program;
    s8 mixer;
    s8 ram_set;
    u8 program_2;
    s8 mixer_2;
    s8 ram_set_2;
    u8 parts;
} Setup;

typedef struct {
    u8 modules;
    u8 unused01;
    u16 delay_base;
    u8 last;
    u8 size;
    u8 returns;
    u8 unused07;
    /* Module 0 and module 2. The driver moves the pointer by 4 bytes to get the next module. */
    u8 kind;
    u8 input;
    u8 coefficients;
    u8 addresses;
    u8 unused0C[4];
    u8 kind_2;
    u8 input_2;
    u8 coefficients_2;
    u8 addresses_2;
} Mixers;
enum { MODULE_SIZE = 4, MODULE_DELAY = 0x20 };

typedef struct {
    u8 speed;
    u8 volume;
    s16 slope;
} EnginePoint;

typedef struct {
    u16 sample;
    s8 from;
    u8 to;
    u8 pan;
    u8 rates;
    EnginePoint points[4];
    s16 pitch;
    u8 unused18[4];
    s16 pitch_slope;
} EngineLayer;

typedef struct {
    u16 last;
    u8 send;
    u8 unused03;
    EngineLayer layers[1];
} EngineSound;

typedef struct {
    u16 last;
    EngineSound *sounds[1];
} EngineList;

typedef struct {
    SampleList *samples;
    u32 unused04[4];
    List *setups;
    List *programs;
    List *sequences;
    List *ram_sets;
    u8 *engine_starts;
    List *curves;
    u8 *voices;
    u32 voices_size;
    u32 ram_samples_to;
    List *voices_to;
    EngineList *engines;
    u32 unused40[5];
    u8 maker[4];
    u8 date[4];
    u8 version[4];
    u32 unused60[2];
    u8 bank_bits;
    u8 wave_limit;
    u16 timer;
    u32 unused6C[2];
    u16 pause_command;
    u16 resume_command;
    u8 unused78[3];
    u8 pedal_up;
    u8 max_effect_notes;
    u8 max_stream_notes;
    u8 max_effect_streams;
    u8 unused7F;
    Sample wave_samples[1];
} SoundData;

/* The sound chips. */

/* Values of the status register. */
enum { INTERRUPTS_OFF = 0x2700, INTERRUPTS_ON = 0x2000, TIMERS_OFF = 0x2200 };

/* The registers of a slot, which plays one note. */
typedef struct {
    u32 start;
    u16 loop_start;
    u16 loop_end;
    u16 envelope;
    u8 envelope_2;
    u8 envelope_end;
    u8 stack_off;
    u8 attenuation;
    u16 modulation;
    u16 pitch;
    u16 lfo;
    u8 unused14;
    u8 send;
    u8 direct;
    u8 returned;
    u32 unused18[2];
} Slot;
/* Bits of the first byte. */
enum { KEYS_CHANGE = 0x10, KEY_ON = 8, SLOT_SILENT = 1 };
/* Bits of `start`. */
enum { SLOT_LOOP = 0x200000, SLOT_8_BITS = 0x100000 };

typedef struct {
    Slot slots[SLOTS];
    u8 control;
    u8 volume;
    u16 ring;
    u8 serial_status;
    volatile u8 serial_in;
    u8 unused406;
    u8 serial_out;
    u8 watch;
    s8 position;
    u8 unused40A[14];
    u16 timers[3];
    u16 interrupts_on;
    u16 interrupts;
    u16 interrupts_clear;
    u16 interrupt_levels[3];
    u8 unused42A[0x1D6];
    u16 stack[0x40];
    u16 unused680[0x40];
    u16 coefficients[0x40];
    u16 addresses[0x20];
    u16 unused7C0[0x20];
    u16 program[0x80][4];
} SoundChip;
/* A value of `stack_off`: the slot writes nothing to the stack. */
enum { STACK_OFF = 2 };
/* A bit of the bank register: the upper half of the sample chips. */
enum { BANK_UPPER = 0x10 };
enum { CONTROL_RAM_4_MBIT = 0x200, CONTROL_18_BITS = 0x100 };
/* The ring buffer of the DSP: 64 KB at 70000. */
enum { RING_64_KB = 0x100, RING_AT_70000 = 0x38 };
/* The number 0 in the format of the ring buffer. */
enum { RING_ZERO = 0x60006000 };
enum { NOTE_TIMER = 0x3C6 };
enum { SERIAL_FULL = 0x10 };
enum { TIMER_A = 0x40, TIMER_B = 0x80 };
/* Bytes for the serial output. */
enum { SERIAL_CLOCK = 0xF0, SERIAL_SONG = 0xF1 };

/* The RAM of the driver. */

typedef struct {
    Slot *slot;
    u8 flags;
    u8 part;
    u8 channel;
    u8 pitch;
    u8 buffer;
    u8 group;
    u8 level;
    u8 order;
    u8 fine;
    u8 priority;
    u16 release;
    u16 ticks;
    u16 key;
    u8 part_fine;
    u8 unused15[11];
} Note;
enum {
    NOTE_COUNTS = 1, NOTE_HELD = 2, NOTE_STREAM = 4, NOTE_EFFECT = 8,
    NOTE_ONE_SHOT = 0x10, NOTE_RELEASED = 0x20, NOTE_PLAYS = 0x40, NOTE_STEPS = 0x80
};
/* NOTE_ONE_SHOT is for a tone without a loop: a note off does not release it. */
/* `order` of an effect has this bit. For an engine sound, `channel` is ENGINE_CHANNEL, `pitch` is the number of the layer, and `buffer` is the offset of the engine. */
enum { ORDER_EFFECT = 0x80, ENGINE_CHANNEL = 0xFF };

/* A sample in ROM goes through a buffer of two halves. The driver writes one while the chip plays the other. `next_watch` is the value of `watch` for the next stream. If the last buffer has the complete loop, `loop_start` and `loop_length` are the start and the end of the loop in the buffer, with flags in bit 31. */
typedef struct {
    u8 flags;
    u8 phase;
    u8 unused02;
    u8 next_watch;
    u32 from;
    u32 *to;
    s32 left;
    u32 *buffer;
    s32 loop_start;
    s32 loop_length;
    u32 unused1C;
} Stream;
enum { STREAM_LOOPS = 1, STREAM_ENDS = 4, STREAM_ON = 0x80 };
enum { STREAM_HALF = 0x1000, STREAM_BUFFER = 0x2000, STREAM_STEP = 0x200, STREAM_FIRST = 0x400 };
/* The stream of a note: note n uses stream n. */
#define STREAM_STOP(note) (*(u16 *)((u8 *)(note) + ((u32)CHIP_1->streams - (u32)CHIP_1->notes)) = 0)

/* Plays a sequence. Player 0 is for songs, the others are for effects. */
typedef struct {
    u8 flags;
    u8 status;
    s16 ticks;
    u8 *event;
    u8 **list;
    u8 unused0C[3];
    u8 number;
} Player;
enum { PLAYER_CHAIN = 1, PLAYER_LIST = 8, PLAYER_SERIAL = 0x20, PLAYER_OPTIONS = 0x60, PLAYER_ON = 0x80 };

typedef struct {
    u8 layers;
    u8 number;
    u8 pan;
    u8 send;
    u8 unused04;
    u8 volume;
    u8 unused06[2];
    u8 notes[8];
} Engine;

typedef struct {
    u8 ticks;
    s8 step;
    u8 time;
    s8 next_step;
} FmSteps;

/* Each chip has such a memory. The vectors, players, engines, queue, parts and bends are only in the first one. The areas with the name `variables` hold the variables below. */
typedef struct {
    u32 vectors[0x80];
    u32 saved_samples[0x40];
    Player players[PLAYERS];
    Engine engines[ENGINES];
    Note notes[NOTES];
    u32 queue[0x100];
    u8 variablesC00[0x18];
    u8 ram_set;
    u8 variablesC19[0x27];
    Part parts[PARTS];
    u8 variablesEC0[0x18];
    u32 used_buffers;
    u8 variablesEDC[4];
    u8 song_notes;
    u8 effect_notes;
    u8 song_streams;
    u8 effect_streams;
    Note *next_note;
    u8 variablesEE8[2];
    u8 ram_set_count;
    u8 variablesEEB[5];
    u8 mixer;
    u8 program;
    u8 variablesEF2[14];
    FmSteps fm_steps[SLOTS];
    u16 bends[CHANNELS];
    u8 unusedFA0[0x60];
    Stream streams[NOTES];
    u8 stack[0xC00];
    u32 waves[0x400];
    SampleList samples;
    u8 sample_memory[0x6CFF0];
    u32 dsp_ring[0x4000];
} ChipRam;
#define CHIP_1 ((ChipRam *)0)
#define CHIP_2 ((ChipRam *)0x200000)
enum { NO_SET = 127, NO_PROGRAM = 127 };

extern ChipRam ram_1, ram_2;
extern SoundChip chip_1, chip_2;
extern u8 bank_register;
extern u32 program_vectors[];
extern SoundData sound_data;

/* The memory of the chip that the driver works on. */
extern ChipRam *chip;
extern ChipRam *chip_saved;
/* Moves a pointer into the memory or the registers of chip 1 to the current chip. */
#define OF_CHIP(pointer) (pointer) = (typeof(pointer))((u8 *)(pointer) + (u32)chip)

extern u8 busy;
enum { BUSY_NOTE_TIMER = 2, BUSY_NOTES = 0x10, BUSY_PLAYERS = 0x80 };
extern s8 direct_change;
extern u32 restart_mark[2];
extern u8 master_volume, song_volume_unscaled, song_volume;
extern u8 next_song_channel;
extern s8 next_song_command;
extern u8 next_song_number;
extern u8 late_ticks;
extern u16 driver_ok;
/* The driver wrote `watch` just now, so it waits before it reads `position`. */
extern u8 position_wait;
extern s8 pan_notes;
extern u8 bank_copy;
extern s8 tick_change;
extern u8 clock_count, clock_on;
extern u8 echo_on;

extern u8 message_status, message_data, message_length, message_left;
extern u16 queue_write, queue_read;
extern u8 queue_count, queue_count_max;
/* `velocity_level` also keeps the depth while the driver changes the LFO. */
extern u8 velocity, velocity_level;
extern u8 key_high, key_low;
extern u8 note_pitch;
extern u16 bend;
/* A layer, or a tone of a kit. */
extern Layer *layer_now;
extern Sample *sample_now;
/* Negative: the sample is in the sound RAM. */
extern s8 sample_place;
extern u8 mono, pan_attenuation;
extern u8 engine_offset;
extern s8 pause_state;
extern u8 fast_mode;
extern u8 fade_out_ticks, fade_in_ticks, fade_out_paused;
/* `fade_target` is the end volume of a fade in (0 to 127), and the `song_volume` after a fade out (0 to 255). */
extern u8 fade_count, fade_volume, fade_target;
extern u8 bank_turn;
extern u8 unused_0EF3, unused_0EFC;
extern u16 unused_0EFE;

extern const u16 common_start_values[];
extern const u16 dsp_words[];
extern const u16 release_times[];
extern const u8 key_pitch[];
extern const u16 pitch_speed[];
extern const u16 pitch_register[];
extern const u16 dsp_input_level[];
extern const u32 memory_waves[];
/* Tables of functions. */
extern const s16 controllers[], commands[], controls[];

/* Messages in the queue: a status byte with the channel, and 1 or 2 data bytes. The last byte of a command is 80 if the command comes from a sequence. The last byte of a note start is the upper part of the key. */
enum { MESSAGE_CONTROL = 0xA000, FROM_SEQUENCE = 0x80 };
#define MESSAGE_VOLUME 0xA0010000
#define MESSAGE_STOP_SONG 0xA0000200
#define MESSAGE_NEXT_SONG 0xA0001580
/* The first data byte of a command: below 10 for the driver, then the banks of the sequences, and from 60 the engine sounds. */
enum { COMMAND_BANKS = 0x10, COMMAND_ENGINES = 0x60 };
/* Commands 00 that stop work at once. */
enum { CONTROL_STOP_ALL = 1, CONTROL_STOP_SONG, CONTROL_STOP_EFFECTS };
/* A bit in the first byte of an effect: the low bits give the player. */
enum { EFFECT_FIXED_PLAYER = 0x10 };
/* The driver sends SERIAL_CLOCK after this number of ticks. */
enum { CLOCK_TICKS = 10 };
/* In the list of a sequence, in place of the address of a pattern. */
#define LIST_END FULL(0xFFFFFFFF)
#define LIST_REPEAT FULL(0xFFFFFFF1)
#define LIST_STOP_ALL FULL(0xFFFFFFF2)
#define LIST_MESSAGE 0x80000000
/* Status bytes and a type of the MIDI standard. */
enum { MIDI_SYSEX = 0xF0, MIDI_SYSEX_NEXT = 0xF7, MIDI_META = 0xFF, META_TRACK_END = 0x2F };

/* start.c */
extern void start(void);
extern void chips_init(void);
extern void slots_init(void);
extern void vectors_copy(void);
extern void driver_init(void);
extern void notes_init(void);
extern void notes_init_chip(void);
extern void streams_init(void);
extern void waves_copy(void);
extern void samples_copy(void);
extern void voices_copy(void);
extern void bus_error(void);
extern void address_error(void);
extern void other_error(void);
extern void error_restart(void);
extern void restart(void);

/* setup.c */
extern void setup_select(void);
extern void command_ram_set(void);
extern void ram_set_load(void);

/* serial.c */
extern void serial_interrupt(void);
extern void queue_put(void);
extern void player_send(void);
extern void player_send_status(void);

/* note.c */
extern void note_interrupt(void);
extern void notes_tick(void);
extern void note_free(void);
extern void event_run(void);
extern void event_branches(void);
extern void event_note_on(void);
extern void note_start(void);
extern void note_begin(void);
extern void note_set(void);
extern void note_find_free(void);
extern void note_take_stream(void);
extern void note_take(void);
extern void event_note_off(void);
extern void note_off(void);
extern void note_off_key(void);
extern void note_release(void);
extern void event_bend(void);
extern void notes_bend(void);
extern void bend_exit(void);
extern void note_bend(void);
extern void note_pitch_set(void);
extern void note_direct_set(void);

/* sample.c */
extern void sample_find(void);
extern void sample_start(void);
extern void sample_start_ram(void);
extern void slot_start(void);
extern void note_exit(void);
extern void caller_exit(void);
extern void plain_exit(void);

/* stream.c */
extern void stream_wait_1(void);
extern void stream_check_1(void);
extern void stream_next_1(void);
extern void stream_wait_2(void);
extern void stream_check_2(void);
extern void stream_next_2(void);

/* controller.c */
extern void event_controller(void);
extern void event_program(void);
extern void controller_none(void);
extern void part_value_set(void);
extern void controller_transpose(void);
extern void controller_fine(void);
extern void controller_bend(void);
extern void controller_curve(void);
extern void controller_direct_level(void);
extern void controller_volume(void);
extern void notes_level_set(void);
extern void controller_pan(void);
extern void notes_pan_set(void);
extern void pan_convert(void);
extern void controller_send_level(void);
extern void controller_send_input(void);
extern void controller_pedal(void);
extern void pedal_notes_release(void);
extern void controller_reset(void);
extern void channel_notes_free(void);

/* lfo.c */
extern void controller_pitch_wave(void);
extern void controller_level_wave(void);
extern void controller_lfo_rate(void);
extern void controller_pitch_depth(void);
extern void controller_level_depth(void);
extern void notes_lfo_set(void);
extern void notes_lfo_set_chip(void);

/* layer.c */
extern void layer_find(void);
extern void controller_attack(void);
extern void controller_decay_level(void);
extern void controller_decay_1(void);
extern void controller_decay_2(void);
extern void controller_release(void);
extern void controller_layer_fine(void);

/* fm.c */
extern void fm_layer_find(void);
extern void part_find(void);
extern void controller_fm_input_1_low(void);
extern void fm_input_low_set(void);
extern void controller_fm_input_1_high(void);
extern void fm_input_high_set(void);
extern void fm_notes_set(void);
extern void fm_notes_set_chip(void);
extern void controller_fm_input_2_low(void);
extern void controller_fm_input_2_high(void);
extern void controller_fm_depth(void);
extern void controller_fm_input_select(void);
extern void controller_fm_time_high(void);
extern void fm_bit_7_set(void);
extern void controller_fm_time_low(void);
extern void fm_bits_set(void);
extern void controller_fm_step_high(void);
extern void controller_fm_step_low(void);
extern void controller_fm_next_high(void);
extern void controller_fm_next_low(void);
extern void controller_fm_wave(void);

/* command.c */
extern void event_command(void);
extern void command_exit(void);
extern void song_request(void);
extern void song_start(void);
extern void song_wait(void);
extern void effect_start(void);
extern void player_clear(void);
extern void driver_command(void);
extern void command_none(void);
extern void command_direct_level(void);
extern void command_control(void);
extern void control_none(void);
extern void control_clock_on(void);
extern void control_clock_off(void);
extern void control_tick_longer(void);
extern void control_tick_shorter(void);
extern void control_pan_notes_on(void);
extern void control_pan_notes_off(void);
extern void control_unused_11(void);
extern void control_unused_12(void);
extern void control_fast_on(void);
extern void control_fast_off(void);
extern void control_key_up(void);
extern void parts_transpose(void);
extern void control_key_down(void);
extern void control_unused_0E(void);
extern void control_stereo(void);
extern void control_mono(void);
extern void returns_update(void);
extern void control_pause(void);
extern void control_echo_on(void);
extern void control_echo_off(void);
extern void control_next_song(void);

/* stop.c */
extern void control_stop_streams(void);
extern void stream_notes_stop(void);
extern void control_reset(void);
extern void control_stop_all(void);
extern void notes_stop(void);
extern void control_stop_song(void);
extern void song_notes_stop(void);
extern void control_stop_effects(void);
extern void effect_notes_stop(void);
extern void note_channel_reset(void);
extern void engines_stop(void);

/* volume.c */
extern void command_volume(void);
extern void song_volume_set(void);
extern void notes_volume_set(void);
extern void volume_scale(void);
extern void command_fade_out(void);
extern void command_fade_in(void);
extern void song_fade_out(void);
extern void song_fade_in(void);

/* dsp.c */
extern void dsp_unpack(void);
extern void dsp_returns_clear(void);
extern void command_program(void);
extern void program_select(void);
extern void program_load(void);
extern void program_exit(void);
extern void program_none(void);
extern void dsp_clear(void);
extern void command_mixer(void);
extern void mixer_set(void);
extern void returns_set(void);
extern void mixer_exit(void);
extern void mixer_error(void);
extern void mixers_find(void);
extern void command_input_level(void);
extern void input_level_set(void);
extern void command_return_pan(void);
extern void return_pan_set(void);

/* player.c */
extern void tick_interrupt(void);
extern void player_tick(void);
extern void player_run(void);
extern void player_event(void);
extern void player_branches(void);
extern void player_command(void);
extern void player_two_bytes(void);
extern void player_last_byte(void);
extern void player_bend(void);
extern void player_program(void);
extern void player_note_off(void);
extern void player_long_key(void);
extern void player_system(void);
extern void player_length(void);
extern void player_meta(void);
extern void player_put(void);
extern void player_next(void);
extern void player_pattern_end(void);
extern void player_step(void);
extern void player_stop(void);
extern void player_repeat(void);
extern void player_pattern(void);
extern void players_stop(void);

/* engine.c */
extern void engine_command(void);
extern void engine_branches(void);
extern void engine_exit(void);
extern void engine_speed(void);
extern void engine_note_set(void);
extern void engine_note_stop(void);
extern void engine_stop(void);
extern void engine_pan(void);
extern void engine_send_level(void);
extern void engine_send_set(void);
extern void engine_send_input(void);
extern void engine_select(void);
extern void engine_volume(void);

#endif
