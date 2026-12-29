#include "network_board.h"

/* Tests and clears both banks of the shared memory. */
void memory_init(void)
{
    MOVE_ZERO(bank_select);
    MOVE_ZERO(network_detail);
    network_status = STATUS_STARTS;
    ZERO(d0);
    ZERO(d1);
    ZERO(d2);
    ZERO(d3);
    ZERO(d4);
    ZERO(d5);
    ZERO(d6);
    ZERO(d7);
    a0 = (u8 *)d0;
    a1 = (u8 *)d1;
    a2 = (u8 *)d2;
    a3 = (u8 *)d3;
    a4 = (u8 *)d4;
    a5 = (u8 *)d5;
    a6 = (u8 *)d6;
    shared_memory_test();
    shared_memory_clear();
    SWAP_BANKS;
    shared_memory_test();
    shared_memory_clear();
}

void unused_87000_clear(void)
{
    register u16 *to A0;
    register s16 count D0;

    ZERO(d1);
    to = unused_87000;
    LOW_WORD(d0) = 16;
    do {
        *to++ = d1w;
    } while (--count != -1);
}

/* Writes a value and stops if the memory does not give it back. */
#define TEST_VALUE(at, value, found) \
    *at = value; \
    HIDE_ADDRESS(at); \
    found = *at; \
    if (found != value) goto error
/* The same for a byte, and then goes to the next one. */
#define TEST_BYTE(value) \
    *bytes = value; \
    HIDE_ADDRESS(bytes); \
    d6b = *bytes++; \
    if (d6b != value) goto error

/* Tests the shared memory with long words, words and bytes. After an error, the even and the odd LEDs blink in turn. */
void shared_memory_test(void)
{
    register u32 *longs A0;
    register u16 *words A0;
    register u8 *bytes A0;
    register u32 even D0;
    register u32 odd D1;
    register u32 found D6;
    register s16 count D7;
    register s16 wait D2;

    longs = (u32 *)&shared_header;
    even = 0x55555555;
    odd = 0xAAAAAAAA;
    d7w = 0x3FFF;
    do {
        TEST_VALUE(longs, even, found);
        TEST_VALUE(longs, odd, found);
        TEST_VALUE(words, d0w, d6w);
        TEST_VALUE(words, d1w, d6w);
        TEST_VALUE(bytes, d0b, d6b);
        TEST_BYTE(d1b);
        TEST_VALUE(bytes, d0b, d6b);
        TEST_BYTE(d1b);
        TEST_VALUE(words, d0w, d6w);
        TEST_VALUE(words, d1w, d6w);
        TEST_VALUE(bytes, d0b, d6b);
        TEST_BYTE(d1b);
        TEST_VALUE(bytes, d0b, d6b);
        TEST_BYTE(d1b);
    } while (--count != -1);
    ZERO(d0);
    return;

error:
    network_status = STATUS_ERROR;
    d0b = 0xAA;
    for (;;) {
        leds = d0b;
        d2w = 0x8000;
        do {
            NOP;
        } while (--wait != -1);
        d0b = ~d0b;
    }
}

void shared_memory_clear(void)
{
    register u32 *to A0;
    register s16 count D7;

    to = (u32 *)&shared_header;
    d0 = 0;
    count = 0x3FFF;
    do {
        *to++ = d0;
    } while (--count != -1);
}
