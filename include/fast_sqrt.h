#ifndef FAST_SQRT_H
#define FAST_SQRT_H
/* The compiler has no builtin for these two instructions. */
#define FAST_SQRT(value) ({ \
    f32 estimate_, root_; \
    __asm__ __volatile__("frsqrte %0,%1" : "=f"(estimate_) : "f"(value)); \
    __asm__ __volatile__("fres %0,%1" : "=f"(root_) : "f"(estimate_)); \
    root_; })
#endif
