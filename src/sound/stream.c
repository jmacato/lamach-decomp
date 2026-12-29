#include "sound_driver.h"

/* The main loop. It runs the events from the queue, and copies samples from the ROM to the buffers. */

#define COPY_44 \
    asm("moveml %a1@+,%d0-%d7/%a0/%a3-%a4\n\tmoveml %d0-%d7/%a0/%a3-%a4,%a2@"); \
    ADD_BYTES(a2, 44)
#define COPY_40 \
    asm("moveml %a1@+,%d0-%d7/%a3-%a4\n\tmoveml %d0-%d7/%a3-%a4,%a2@"); \
    ADD_BYTES(a2, 40)
#define CLEAR_48 asm("moveml %d0-%d7/%a0-%a1/%a3-%a4,%a2@-")
#define CLEAR_44 asm("moveml %d0-%d7/%a1/%a3-%a4,%a2@-")
#define CLEAR_40 asm("moveml %d0-%d7/%a3-%a4,%a2@-")
#define COPY_4 *to++ = *from++
#define CLEAR_4 *to++ = 0
#define TIMES_4(statement) statement; statement; statement; statement
#define TIMES_16(statement) TIMES_4(TIMES_4(statement))
#define TIMES_128(statement) TIMES_4(TIMES_16(statement)); TIMES_4(TIMES_16(statement))
/* The rotation of a register that nothing uses takes time. */
#define ROTATE(bits) asm("rorl %0,%%d1" : : "i"(bits))

/* Each chip has its own copy of the code, for more speed. */
#define THIS(name) name##_1
#define OTHER(name) name##_2
#include "sound_stream.h"
#undef THIS
#undef OTHER

#define THIS(name) name##_2
#define OTHER(name) name##_1
#include "sound_stream.h"
