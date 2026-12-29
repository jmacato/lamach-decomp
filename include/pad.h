#ifndef PAD_H
#define PAD_H

#include "types.h"

/* The gun pads have the first two bits, system_pad has the others. */
enum {
    PAD_TRIGGER = 1, PAD_START = 0x100,
    PAD_COIN1 = 1, PAD_COIN2 = 2, PAD_TEST = 0x400, PAD_SERVICE = 0x800
};

/* The second gun pad in the debug pages. */
enum {
    PAD_BUTTON1 = 1, PAD_BUTTON2 = 2, PAD_BUTTON3 = 4,
    PAD_DOWN = 0x10, PAD_UP = 0x20, PAD_RIGHT = 0x40, PAD_LEFT = 0x80
};

typedef struct { u16 held, last, pressed, released; } Pad;
typedef struct { u8 now, last, middle; s8 delta; } Axis;

extern Pad pads[5];
extern Pad system_pad;
extern Axis axes[8];

/* The lamps and the motors of the cabinet, one bit for each. */
typedef struct { u8 unused, bits; } OutputPort;

extern OutputPort output_port;

extern void pad_update(Pad *pad, u16 held);

extern s32 system_buttons_read(Pad *pad);

extern void inputs_read(void);
#endif
