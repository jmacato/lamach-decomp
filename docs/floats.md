# Floating point code

## Conversions

| Machine code | C | Example |
|---|---|---|
| `fctiwz; stfd; lwz` | float to `s32` | `shard_update` |
| the same with `lhz` at offset 6 of the slot, or `lbz` at offset 7 | the result goes to a half word or a byte, `p->angry = p->angry * 0.95;` with an `s16` field | `ai_walk_steer` |
| `xoris; stw; lis 0x4330; stw; lfd; fsub` | `s32` to float. The constant is 4503601774854144 | `time_left_draw` |
| the same without `xoris` | `u32` to float. The constant is 4503599627370496 | `path_read_view` |
| `fcmpu` with 2147483648, then `cror; fsub; xoris` | float to `u32` | `jet_pack_draw` |

- All conversions of one kind use one stack slot in a function (`rs6000_stack_temp`). The slot lies behind the objects that got a place before the first conversion.
- The load of the integer can come later, after a load of the other operand. `total += (s32)x` does the conversion first (`camera_run`).
- `(s32)` in front of an argument for a `u8` parameter gives `lwz`, and no cast gives `lbz`. The last converted argument has `lbz` in both forms (`fog_run`).
- A `u8` in a product with a double constant converts from a signed integer (`xoris`). `(f64)speed` or a plain assignment converts from an unsigned one.
- `VEC_INC_BY(camera.position, front, speed)` with an integer `speed` makes the address of `camera` in front of the conversion (`camera_debug_move`). `f32 k = speed;` in front of it makes the address after it. In the same way, `global * (a + b)` makes the address first, and `(a + b) * global` makes it last.
- In a loop, the first half of an integer conversion (`xoris; stw; stw; lfd`) can move out, but the `fsub` stays (`attract_lines_draw`). The source has the full conversion in the loop.
- If two places need the same conversion, the compiler joins the `fctiwz`, but each place keeps its own `stfd`. So a `stfd` that nothing reads is a repeated expression (`shape_create_disc`, `movie_engine_boost_draw`), or a value for a variable without a use (`motion_read_object_smooth`).

## `f32` and `f64`

- A constant without `f` makes the operation a double. `x *= 0.5` on an `f32` gives `fmr; fmul; frsp`, and `x *= 0.5f` gives `fmuls`.
- The conversion from `f32` to `f64` prints `fmr` only if the two registers are different (`extendsfdf2`). So a copy that only a double operation uses is the conversion of an `f32` to `f64`. For a comparison, both sides must come from such copies: `angle < camera.zoom * -1.0` (`camera_misses`).
- A parameter that the function changes stays in f1. `fmr f30,f1` is then its conversion to double, and no second variable is necessary (`water_hit_create`).
- `fctiwz` of a parameter does not prove an `f64`. `(s32)x` prints no conversion to double if `x` has no later use. `movie_engine_boost_draw` and `movie_engine_draw` have an `f32` parameter. With `f64`, two saved registers change places.
- `frsp; fmr; fadd; frsp` is `size = (f32)(length * MARK_GROWTH) + MARK_NEAR_SIZE;` with the constants 0.02 and 0.5 (`target_mark_blink_draw`).
- A function without `frsp` at its end, whose callers do not round the argument, takes and returns `f64`: `gamma_spline_value` and the handwritten `square_root`. `float_to_exponent_text` and `float_to_decimal_text` take an `f64`.
- A call without a prototype passes a double. `tower_gun_draw` gives the double -0.5 to `view_has_point_or_near`, whose parameter is an `f32`.

## Arithmetic that the compiler changes

| C | Machine code | Example |
|---|---|---|
| `x * 2.0` | `fadd x,x`. `2.0f` gives `fadds` | `ground_hit_create_far` |
| `x *= -1.0f` | `fneg`. The constant -1.0 stays in `.rodata`. `x = -x` leaves no constant | `parked_car_draw` |
| `(x + 1.0) * k + 1.0` | `fmadd x,k,k; fadd` | `water_far_run` |
| `turn *= 1.0f + x * 0.0001f` | `fmadds x,turn,turn`. The constant 1.0 stays in `.rodata` | `ride_steer` |
| `(x * 0.6 + 1.0) * k * 65536.0` | `fmul; fmadd; fmul`, with `k` two times in the `fmadd` | `jet_pack_draw` |
| `x * 1.0` | nothing. `VEC_SCALE(aim, 1.0)` with `aim` in memory keeps the loads and the stores | `auto_aim_nearest` |
| `x * 0.0f + y * 0.0f + z * -1.0f` | the products with 0.0 stay, and -1.0 becomes a negation | `reflection_send` |
| `v += k * SIGN(x)` with `x < 0.0f ? -1.0f : 1.0f` in the macro | `fneg; fadds` in one arm, `fadds` in the other. -1.0 stays in `.rodata` | `breakable_update` |
| `v += x < 0.0f ? -k : k` | `fsubs` in one arm | |
| `0.7 * 0.7`, `1.0 + (200.0 - 60.0) / 60.0 * 0.06` in the macro `FIT_SIZE` | one constant, 0.48999999999999994 or 1.1400000000000001 | `car_draw`, `ground_hit_create_near` |
| `score = 1.0f; score += 50.0f;` | the constant 51.0. The constant 50.0 stays in `.rodata` | |
| `x += -0.03` | `fadd` with a negative constant. `x -= 0.03` gives `fsub` | |
| `x / 2.0f` | `fdivs`, not a product | `burst_create` |

- An odd last digit of a double constant shows a folded sum or product.
- `x = x * x + y * y + z * z;` in the variable of the first difference gives other registers than a new variable for the sum (`tank_gun_fire`).
- `speed = vec_dot(a, b); VEC_MUL(push, normal, -1.0f * speed);` and `speed = -vec_dot(a, b); VEC_MUL(push, normal, speed);` give different registers for the last product (`player_move`).
- `v.x += a.x * k;` and the same sum in a variable give different registers. If the store follows the sum directly, write `+=`.
- If two factors in different blocks have the same register, they are one variable (`motion_run`). If the registers are different, each block has its own variable.

## Tests

- `fcmpu; blt` with the work after it is `if (!(speed < 0.1)) { ... }` (`ai_runaway`). `if (speed >= 0.1)` gives `cror; bns`.
- `y > 0.0 ? y : -y` loads `y` one time. `if (y > 0.0) rise = y; else rise = -y;` loads it again in the arms (`bike_rider_draw_flames`).
- `if (direction.y < 0.0) direction.y *= -1.0;` gives `fcmpu; bge; fneg` (`enemy_large_explosion_update`).
- `MAX(MIN(3.0f, x), 0.0f)` with the usual macros compares three times and calculates `x` again (`stage_select_page_run`).
- `lis; addi` of a float constant without a load comes from a limit that nothing uses: `distance = 1.0f - length / 20.0f; if (distance < 0.0f) distance = 0.0f;` (`alcatraz_boss_move`). The compiler removes the test late, and the address stays.
- `if (turn >= 0.0f) turn += -65536.0f; else turn += 65536.0f;` gives two arms that load an address, and one `lfs; fadds` (`motion_read_object_smooth`). With `-= 65536.0f`, the arms do not join.

## Constants in `.rodata`

- `easy_fp_constant` in `rs6000.c` divides the constants into two groups. An `f32` is easy if one instruction can make its word. An `f64` is easy if one instruction can make each of its two words.
- An easy constant gives `lis; addi; lfs 0()` or `lfd 0()`. It enters `.rodata` late, during register allocation. All other constants give `lis; lfs @l()` and enter `.rodata` when the compiler reads the statement. So they stand in front of the easy ones.
- A constant that no code loads shows an expression that the compiler changed, or a result that nothing uses. `./lamach peek` prints the constants of a function. If the constants after a place do not match, write the missing expression at that place of the source.
- A float literal always has offset 0. A load with an offset from the address, or the address in a call, shows an object or the initializer of a local variable (`la_draw_south_block`).
- `const f32 speed = 100.0f;` puts this constant first in the constants of its block (`camera_debug_move`).
- `miss = -1.0f;` at the start and `return miss;` at the end put the constant early in `.rodata`, but load it at the end (`player_bullet_hit`).
- The code loads a constant in a local variable at the assignment (`f32 step = 1.0f;` in `prop_editor_run`). It loads a literal at each use, after the first operand.
- In front of a loop with stores, the code loads a `const` structure, but not a plain global (`no_speed` in `yosemite_tower_update`).

## Absolute value with two registers

The ROM has `fabs f12,f1` where the code does not use the input again. The compiler normally gives the output the register of the input. These forms of `__builtin_fabs` give two registers:

- `word_fabs(angles.y)` with the inline function in `include/fabs.h`: the input stays in memory until the last step of register allocation (`player_turn`, `camera_turn`, `camera_target_find`). The union has an integer mode, and the loop makes the compiler prefer a float register. So the value gets no register of its own. The end of the loop makes the compiler forget addresses, and `view = &camera;` in front of it keeps the address in `camera_turn`.
- The input is a variable that another block also uses: `value` in `los_angeles_ride`.
- The output is a variable that another block also uses: `factor` in `ride_steer`. `half = factor * 0.5f` in its own variable keeps the number of uses of `factor` at 6, so the other variable gets its register first.
- The `fabs` stands in the two arms of an `if` (`float_to_fixed`, `-O2`). The scheduler cannot move it down, and the compiler joins the two equal ends later. The `do { } while (0)` in this function and in its macro `SET_SIGN` set the order of the registers.

`docs/registers.md` explains how to see the number of uses.

## Float to integer in `reflection_update`

The ROM has `fctiwz f0,f13; stfdx f0,0,r8; lwz r9,4(r8)`. No C gives `stfdx f0,0,r8` with this compiler:

- `(s32)value` always stores to the stack with `stfd f0,8(r1)`.
- `print_operand_address` in `rs6000.c` writes the base register first, and `REG_OK_FOR_BASE_P` does not permit r0 as the base. An indexed store with a zero in r0 gives `stfdx f13,r8,r0`.
- 71 functions of `main` have an indexed access with base 0: 30 plain ones, 37 byte-reversed ones and 4 handwritten ones. In the sources in C, this access always comes from inline assembly.

`float_to_int` in `include/asm.h` has `fctiwz` and `stfdx`.

## Variables and arguments

- The handwritten function `atan2_angle` reads f5 in front of its first write, but its callers do not pass f5. So it has no parameter for it.
- A copy between two registers is a statement of the source, if no call uses these registers (`fire_trail_run`, `player_hits_keep`).
- A float load in the middle of an expression belongs to the expression, although a later statement uses its value again. The source has the memory operand at each use (`ai_air_bike_free`).
