#ifndef AUDIT_H
#define AUDIT_H

#include "types.h"

typedef struct {
    u32 high, low;
} Time;

typedef struct {
    u32 coin_credits;
    u32 coins[4];
    u32 service_credits;
    u32 games;
    u32 spare1;
    Time total_time, play_time, games_time;
    u32 longest_game, shortest_game;
    u8 spare2[12];
    u8 credit[4];
    u16 sums[16];
    u8 spare3[8];
} Audit;

typedef struct {
    u8 spare[40];
    u16 count[20];
} Histogram;

typedef struct {
    Audit audit;
    Histogram lengths;
} Record;

typedef struct {
    u8 id[6];
    u16 sum;
    s32 version;
    Record first, second;
} Backup;

extern Time clock_now;
extern Audit bookkeeping;
extern Histogram play_length_histogram;
extern const Audit audit_empty;
extern const Histogram histogram_empty;

/* A time in the form that the bookkeeping page shows. */
typedef struct {
    u8 unused, seconds, minutes, hours;
    s32 days;
} PlayLength;

extern const u16 play_length_limits[];
extern const u16 crc_table[];
#define FIRST_SUM 0xDEBDEB00
extern const char backup_id[];
extern const s32 backup_version;
extern u16 backup_frames;

extern s32 play_length_record();
extern Time time_add(Time a, Time b);
extern Time time_subtract(Time a, Time b);

extern u16 crc16(const void *data, s32 count, s32 skip);

extern s32 backup_load(void);

extern void backup_read(u32 address, void *data, u32 size);

extern void backup_write(const void *data, u32 address, u32 size);

extern void crc16_bank();

extern void backup_save(void);

extern void bookkeeping_clear(void);

extern void bookkeeping_update(void);

extern Time time_divide(Time total, Time count);
extern s32 time_compare(Time, Time);
extern Time time_remainder();
#endif
