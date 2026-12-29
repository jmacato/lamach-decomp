#include "sound_driver.h"

/* These controllers change the layer or the tone of the last note, in the copy of the voices in the RAM. The next notes use the new values. For a tone, `controller_layer_fine` changes `pitch`, which is at the place of `fine`. */

/* If the part did not play a note, the controller has no effect. */
void layer_find(void)
{
    register Part *part A0;

    d1 = 0;
    d1w = part->layer;
    if (d1w == 0) {
        JUMP(caller_exit);
    }
    a1 = (u8 *)d1;
}

void controller_attack(void)
{
    register Part *part A0;
    register Layer *layer A1;
    register u8 value D0, channel D5;
    register s16 count D7;

    if ((s8)value >= LIMIT(31)) {
        d0 = 31;
    }
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            layer_find();
            SECOND_BYTE(layer->envelope[0]) &= ~31;
            SECOND_BYTE(layer->envelope[0]) |= value;
        }
        part++;
    } while (--count != -1);
}

void controller_decay_level(void)
{
    register Part *part A0;
    register Layer *layer A1;
    register u8 value D0, channel D5;
    register s16 count D7;

    if ((s8)value >= LIMIT(31)) {
        d0 = 31;
    }
    d0w <<= 5;
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            layer_find();
            layer->envelope[1] &= 0x7C1F;
            layer->envelope[1] |= d0w;
        }
        part++;
    } while (--count != -1);
}

void controller_decay_1(void)
{
    register Part *part A0;
    register Layer *layer A1;
    register u8 value D0, channel D5;
    register s16 count D7;

    if ((s8)value >= LIMIT(31)) {
        d0 = 31;
    }
    d0w <<= 6;
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            layer_find();
            layer->envelope[0] &= ~0x7C0;
            layer->envelope[0] |= d0w;
        }
        part++;
    } while (--count != -1);
}

void controller_decay_2(void)
{
    register Part *part A0;
    register Layer *layer A1;
    register u8 value D0, channel D5;
    register s16 count D7;

    if ((s8)value >= LIMIT(31)) {
        d0 = 31;
    }
    value <<= 3;
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            FAR;
            layer_find();
            FIRST_BYTE(layer->envelope[0]) &= 7;
            FIRST_BYTE(layer->envelope[0]) |= value;
        }
        part++;
    } while (--count != -1);
}

void controller_release(void)
{
    register Part *part A0;
    register Layer *layer A1;
    register u8 value D0, channel D5;
    register s16 count D7;

    if ((s8)value >= LIMIT(31)) {
        d0 = 31;
    }
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            layer_find();
            SECOND_BYTE(layer->envelope[1]) &= ~31;
            SECOND_BYTE(layer->envelope[1]) |= value;
        }
        part++;
    } while (--count != -1);
}

/* The value 64 is the normal pitch. */
void controller_layer_fine(void)
{
    register Part *part A0;
    register Layer *layer A1;
    register u8 value D0, channel D5;
    register s16 count D7;

    if ((s8)value >= LIMIT(64)) {
        value &= 63;
    } else {
        value |= 0xC0;
    }
    part = ram_1.parts;
    d7 = PARTS - 1;
    do {
        if (part->flags && channel == part->channel) {
            layer_find();
            layer->fine = value;
        }
        part++;
    } while (--count != -1);
}
