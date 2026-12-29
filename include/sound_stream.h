/* The part of src/sound/stream.c that is there for each chip. THIS(name) and OTHER(name) give the names for this chip and for the other one. */

void THIS(stream_wait)(void)
{
    register Stream *stream A6;

    THIS(chip).watch = stream->next_watch;
    position_wait = 1;
    if (queue_count != 0) {
        event_run();
        position_wait = 0;
    }
    FALL_INTO(THIS(stream_next));
}

/* After the last stream, the streams of the other chip are next. */
void THIS(stream_next)(void)
{
    register Stream *stream A6;

    d0 = (u32)stream;
    d0w += sizeof(Stream);
    if (d0w == (u16)(u32)&CHIP_1->streams[NOTES]) {
        stream = OTHER(ram).streams;
        JUMP(OTHER(stream_check));
    }
    stream = (Stream *)d0;
    FALL_INTO(THIS(stream_check));
}

/* `phase` goes from 0 to F0 in steps of 512 bytes. In each half of the buffer, the copy waits until the chip plays the other half. */
void THIS(stream_check)(void)
{
    register Stream *stream A6;
    register Slot *slot A5;
    register u32 *from A1, *to A2;
    register u8 phase D2, bank D1;
    register u32 left D5;
    register u16 rest D5, offset D0;

    if ((s8)*a6 >= 0) {
        JUMP(THIS(stream_wait));
    }
    phase = stream->phase;
    if (phase == 0) {
        if (position_wait) {
            ROTATE(8);
            ROTATE(8);
            ROTATE(8);
            ROTATE(8);
            ROTATE(4);
            NOP;
            NOP;
            NOP;
        }
        if (THIS(chip).position >= 0) {
            JUMP(THIS(stream_wait));
        }
        to = stream->buffer;
        goto copy;
    }
    if (phase == 0x80) {
        if (position_wait) {
            ROTATE(8);
            ROTATE(8);
            ROTATE(8);
            ROTATE(8);
            NOP;
            NOP;
            NOP;
            NOP;
        }
        if (THIS(chip).position < 0) {
            JUMP(THIS(stream_wait));
        }
        if (*a6 & STREAM_ENDS) {
            goto last_loop;
        }
    }
    to = stream->to;

copy:
    left = stream->left;
    if ((s32)left < 0) {
        goto end;
    }
    left -= STREAM_STEP;
    stream->left = left;
    d0 = stream->from;
    AND_LONG(d0, 0x00FFFFFF);
    from = (u32 *)d0;
copy_step:
    bank = bank_turn;
    bank &= 15;
    bank |= sound_data.bank_bits;
    bank |= FIRST_BYTE(stream->from);
    bank_copy = bank;
    bank_register = bank;
    phase += STREAM_STEP >> 5;
    stream->phase = phase;
    THIS(chip).watch = stream->next_watch;
    position_wait = 0;
    TIMES_4(COPY_44);
    TIMES_4(COPY_44);
    TIMES_4(COPY_40);
    stream->from += STREAM_STEP;
    stream->to = to;
    JUMP(THIS(stream_next));

end:
    if (LONG(!(*a6 & STREAM_LOOPS))) {
        goto last_step;
    }
    d0 = stream->loop_length;
    if ((s32)d0 >= 0) {
        /* The buffer does not have the complete loop: the stream goes on at the start of the loop. */
        left = -left;
        d0 -= left;
        stream->left = d0;
        left += stream->loop_start;
        stream->from = left;
        from = (u32 *)left;
        goto copy_step;
    }
    if ((s8)FIRST_BYTE(stream->loop_start) >= 0) {
    last_loop:
        /* The complete loop is in the buffer. The chip repeats it without the driver. */
        THIS(chip).watch = stream->next_watch;
        position_wait = 1;
        d1 = (u32)stream;
        d1w &= (NOTES - 1) * sizeof(Stream);
        slot = chip_1.slots;
        a5 += d1;
        d0w = LOW_HALF(stream->loop_start);
        d0 = d0 << 16 | d0 >> 16;
        d0w = LOW_HALF(stream->loop_length);
        AS(u32, slot->loop_start) = d0;
        *(u16 *)a6 = 0;
        JUMP(THIS(stream_next));
    }
    THIS(chip).watch = stream->next_watch;
    position_wait = 1;
    SET_FLAG_AT(*a6, STREAM_ENDS);
    stream->phase = 0x80;
    JUMP(THIS(stream_next));

last_step:
    THIS(chip).watch = stream->next_watch;
    position_wait = 0;
    phase += STREAM_STEP >> 5;
    stream->phase = phase;
    rest &= STREAM_STEP - 4;
    if (rest == 0) {
        ADD_BYTES(a2, STREAM_STEP);
        stream->to = to;
        d0 = 0;
        HIDE_DATA(d0);
        d1 = d0;
        d2 = d0;
        d3 = d0;
        d4 = d0;
        d5 = d0;
        d6 = d0;
        d7 = d0;
        a0 = (u8 *)d0;
        a1 = (u8 *)d0;
        a3 = (u8 *)d0;
        a4 = (u8 *)d0;
        TIMES_4(CLEAR_48);
        TIMES_4(CLEAR_48);
        CLEAR_44;
        CLEAR_44;
        CLEAR_40;
        JUMP(THIS(stream_next));
    }

    /* The end of the sample, and then silence. */
    bank = bank_turn;
    bank &= 15;
    bank |= sound_data.bank_bits;
    bank |= FIRST_BYTE(stream->from);
    bank_copy = bank;
    bank_register = bank;
    from = (u32 *)stream->from;
    stream->left = 0x80000001;
    offset = STREAM_STEP;
    offset -= rest;
    offset >>= 1;
    BRANCH_INTO(words, offset, a0);
words:
    TIMES_128(COPY_4);
    rest >>= 1;
    BRANCH_INTO(silence, rest, a0);
silence:
    TIMES_128(CLEAR_4);
    stream->to = to;
    JUMP(THIS(stream_next));
}
