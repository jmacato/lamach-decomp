# C forms and machine code

This note has the passes of the compiler, the forms for calls, macros and integer arithmetic, and the special facts of single functions. Tests and loops are in `docs/control.md`, floats in `docs/floats.md`, memory and the stack in `docs/memory.md`, and registers in `docs/registers.md`.

## Work on a difference

1. Correct missing and extra instructions, branches and the size of the frame.
2. Correct the order of the instructions. Start at the first difference, because later differences often come from it.
3. Correct the registers.

- Write the C that a person writes: `for` loops, structures, arrays, `switch`, compound assignments and the full statement in each arm. The compiler joins equal ends, shares equal values and moves constants out of loops. Integer casts, `goto` lines and extra variables are the most frequent cause of a difference.
- Use the functions in front of and behind the function. Functions of one file often have the same macros, types and forms.
- To compare several forms, write them in one file between `#if V == 1`, `#elif V == 2` and `#endif`. To compile a form, run these commands with `-DV=1`, and then with `-DV=2`:

```sh
cc -E -P -undef -nostdinc -Iinclude -Ibuild -include build/names.h -DV=1 test.c -o test.i
build/gcc-powerpc/cc1 -quiet -O1 test.i -o test.s
```

- `./lamach match` keeps the assembly of a source as `build/match/<address>.s`.
- If the tests do not show the reason, read the source of the compiler in `build/gcc-powerpc/gcc/`.

## Passes of the compiler

| Pass | File | Effect on the machine code |
|---|---|---|
| jump | `jump.c` | copies loop tests, makes masks from branches, exchanges the parts of an `if` |
| common subexpressions | `cse.c` | keeps values, addresses and constants in registers until the next label |
| loop | `loop.c` | moves values out of a loop, and replaces an index with a step of an address |
| flow | `flow.c` | removes dead stores and values, makes instructions with update |
| combine | `combine.c` | joins two or three instructions |
| register allocation | `local-alloc.c`, `global.c`, `reload1.c` | gives registers, and puts float constants into `.rodata` |
| cross jumping | `jump.c` | joins equal ends of arms |
| scheduling | `sched.c` | changes the order of instructions, only with `-O2` |

`fold-const.c` changes an expression in front of all passes. `expr.c` and `rs6000.md` choose the first instructions.

With `-O2`, the scheduler hides some of the order of the source. It moves the load of a structure member over the store of a scalar. It does not move the load of `*p` over such a store, if `p` is a plain `u32 *`. The place of `p++`, in an expression or as a statement, still shows in the order of the `addi` instructions (`dct_strip_store_gray`).

## Calls and prototypes

- `crclr 6` or `crset 6` in front of a call shows that the function has no prototype there, or that its prototype ends with `...`. `crset 6` shows float arguments. Write `extern void f();`.
- A call with float arguments and without `crclr 6` or `crset 6` needs a full prototype in front of it, also in the same file.
- If one function calls `f` with `crclr 6` and a later one calls it without, write `extern void f();` at the top. Put the full prototype directly in front of the later function (`attract_start` in `game.c`).
- A call with extra arguments and no `crclr 6` shows parameters that the function does not use.
- A free value in r4, r5 or f2 in front of a call can be an argument of this call (`stage_test_menu_run`). A call through a pointer has its arguments in the same way (`ai_shoot`).
- A function that only forwards a call gives the same code with unused parameters and with `(void)`. If no caller passes arguments, use `(void)`.
- `translate()` stays a call. If the ROM loads three floats in front of `bl mat_translate`, call `mat_translate` directly.
- The compiler itself calls `mem_fill` (`memset`) and `mem_move` (`memcpy`). `config/names.tsv` gives their addresses.
- `mat_load(mat_make_translation(x, y, z))` gives two calls with nothing between them, because the first one returns the matrix (`ground_hit_sphere`).
- In `return f(a) + g(a);`, both values get registers across the calls. `count = f(a); count += g(a); return count;` saves r30 and r31 without a use (`enemy_and_boss_count`).

## Macros and inline functions

Repeated code without a call comes from a macro or a `static __inline__` function:

| Sign in the machine code | Source |
|---|---|
| the code uses the variables and stack places of the caller | macro |
| copies of float and structure arguments, an own slot for conversions | inline function |
| the code loads a value in front of a test inside it | inline function with a value parameter |
| the code loads a value after this test | macro, or inline function with a pointer parameter |
| `neg.; beq; bl` | `roll(-x)` with `static __inline__ void roll(s32 angle) { if (angle) mat_rotate_z(angle); }` (`shot_run`). The text `if (-x) mat_rotate_z(-x);` gives `mr.; beq; neg` |
| the result stays in f1 for the next operation | inline function that returns the value of a call (`breakable_update`) |
| a pointer sum with the scaled indexes first | pointer argument of an inline function (`texture_write_next_level`) |
| addresses and constants again without a label between | macro with `do { } while (0)` (`street_car_update`) |

- `fold-const.c` changes `line - (first - 10)` into `line + 10 - first`. An inline function, or a variable for `first - 10`, keeps the inner value (`list_locate` in `place_editor.c`, `back` in `text_control.c`, `health_left` in `aircraft.c`).
- The order of the parameters of an inline function shows in the ROM. The compiler copies the arguments from left to right. A parameter whose address the function takes comes last (`number` of `put_signed` in `text_printf.c`).
- An inline function with an early `return` replaces a `goto` out of a loop or a `switch`.
- `store_le(x, out); out++;` in two statements steps the pointer after the store. `store_le(x, out++)` copies it first (`render_config_set`). With an index, `store_le(x, &buffer[words++])` is right (`gamma_table_reset`).
- A macro with a block variable, `{ s32 angle = expr; if (angle) f(angle); }`, frees its register after each use. A variable of the function keeps one register for all uses.

## Integer arithmetic

| C | Machine code | Example |
|---|---|---|
| `x % 7` with an unsigned `x` | first `x / 7`: `mulhwu; subf; srwi 1; add; srwi 2`. The multiplier has 33 bits: `h = mulhwu(x, m)`, then `(((x - h) >> 1) + h) >> s`. Then a product and `subf` | `game_page` |
| `x / 3` with a signed `x` | `mulhw; srawi 31; subf`. An `s16` field also has `extsh` after it | `flipbook_run` |
| `x / 2` with a signed `x` | `srawi; addze` | `gamma_data_run` |
| `(p - q) / 3` with two `u32 *` | `subf; srawi 2`, then the division. The sign comes from the difference in bytes, not from the shifted value | `texture_list_sent_count` |
| `time / FRAMES_PER_SECOND / 10` | one division by 570 | `name_entry_clock_draw` |
| `t % COUNT(table)` | unsigned (`mulhwu`), because `sizeof` is unsigned | |
| `n % step` with a variable | `divw; mullw; subf` | `smoke_column_run` |
| `a * -5 + b * -10` | two products, `neg; subf` | `stage_result_calculate` |
| `x == y` in a value | `xor; subfic; adde` | |
| `a && b` in a value | two carries and `and` | `chip_test_show` |
| `(ids[7] << 27 \| ids[6] >> 5) & 0xFFFFFFF` | two `rlwinm` and one `or`, with one mask | `jtag_find_chips` |
| `x &= ~(1 << n)` | `rlwnm` with the mask -2 | `start_lamp_update` |

- In `a + C + b`, the compiler adds the constant to `b`. In `a + (b + C)`, it adds the constant to `a`. So `active_player_count * 2 - 1 + attack_pause_short` adds -1 to `attack_pause_short` (`ai_wants_attack`). The operator `|` has the same rule: `TEXTURE_OFFSET_ON | ((page & 1) << 14) | ((x & 0x7F) << 7)` adds the constant to the part with `x` (`node_texture_offset_set`).
- A separate variable or statement keeps a sum as it is: `last = width - 1; next_row = (next_row - last) * sizeof(u16);` (`tiles_step_block_fill_16`).
- `digit = score / power; digit %= 10;` in two statements keeps the constant of the division in the loop (`name_score_draw`).
- If a call or a label is between two equal expressions, the code calculates both.

The macro `ABS(x)`, which is `((x) < 0 ? -(x) : (x))`, depends on the type of `x`:

| Type and form | Machine code |
|---|---|
| `s32`, in a product, a division or a compare | `srawi; xor; subf` |
| `s32`, assigned to a variable or returned | `nor; srawi; neg; and; andc; or` |
| `s32` in a sum, a difference or a shift, and `int` in a larger expression | a branch, with the full expression in both arms |
| `x > 0 ? x : -x` | `srawi; xor; subf` for both types |

So `stage_select_page_run` needs `extern int stage_select_time;`. `s32` is a `typedef`, and `fold-const.c` treats it as another type.

## Order of loads and stores

- `a = b = c = 0;` makes the addresses in the order a, b, c and stores c first. `lis` directly in front of each `stw` shows separate statements (`game_start_new`).
- `to.y = from.y = line * 4.0;` stores `from.y` first (`attract_lines_draw`).
- The code first loads the operand that comes first in the source. This is also true for the `lis` of a global in front of a longer operand.
- `random_first += 0x2F112769 + random_second;` adds the constant first and then the variable (`random_range`). `x = x + C + y;` adds `C` to `y`.
- `burst->particles = particle = heap_alloc(n);` gives `mr r31,r3; stw r31` (`burst_create`).
- `n = p->a; p->a = n + 1;` and `p->a++` differ in the extension of small fields. `docs/registers.md` has the forms.
- If a function reads a value again after a call or after a store of the same type, the code loads it again. A local variable for it removes the load.

## Inline assembly

- A constant that goes directly into an operand `"r"` of inline assembly gets its register late: `li r7,39; lis r8,0xfe08; ori r8,r8,4; stb r7,0(r8)`, with the value in front of the address. A C pointer gives the address first, in r9, r10 or r0. So `sound_port_init`, `sound_send` and `sound_port_run` use `port_read` and `port_write`. `sound_port_read` has the form of a C pointer.
- `store_le`, `load_le`, `load_word` and `store_word` in `include/special.h` give `stwbrx`, `lwbrx`, `lwzx` and `stwx` with the fixed zero index.
- No value moves over a `volatile` assembly statement. `detail = 0.5 / FAST_SQRT(x); layer_current->detail = detail;` gives the load of the target after the root (`layer_set_view`).
- The result of `FAST_SQRT` often needs its own variable, or `root = FAST_SQRT(root);` as its own statement (`ray_sphere_enter`).

## Special facts of single functions

| Function | Fact |
|---|---|
| `alcatraz_boss_heavy_ai` | `limit = active_player_count == 2 ? 86 : 43;` is a statement in front of `if (++boss->ai_count2 < limit)`. In one expression, the compiler loads the counter first |
| `assign_menu_run` | the loop is `do { } while ((u32)assign_last_item >= item);`. A `for` loop has a test in front of it |
| `attract_coin_part` | `(u32)credit < coin_start_cost(1)` compares unsigned values. The plain `if (credit > 0)` around it stays a branch |
| `bookkeeping_values_draw` | the call of `time_divide` returns a structure, so its first argument is in r4 |
| `chip_test_show` | the source compares each sum with the one in front of it, `sums[i + 1] == sums[i]`. Variables for the sums give `xori 0xffff` |
| `civilian_run` | `civilian_list_remove(p); task_delete(p); return;` stands two times in the source. A `goto` changes the loop |
| `clock_read` | `*pair++ = (*digit++ >> 24 & 15) << 4 \| (low >> 24 & 15);`: the step of `digit` comes after the store. `clock->year >= 0x96 ? 0x19 : 0x20` cannot change places with `clock->year < 0x96 ? 0x20 : 0x19` |
| `coin_count_needed` | the 8 bytes of `Slot now` are in r11 and r12, because the structure fits in two registers |
| `coin_start_cost` | `if (game_settings.cost[TO_START] * 2 == game_settings.pair_cost[TO_START])` has `return ... * seats;` in its arm and `return -1;` after it. The opposite test keeps a copy of the argument |
| `dct_block_color` | the column loop reads `dct_cosines_turned` by its name. The assignment to `cosines` in front of it has no reader. It gives this pointer two values, so the compiler reads the table again in each pass of the row loop. The original C is not known |
| `dct_decode` | `mask.next = ...` has no store in the ROM. The inline function `bits_next_32` writes the same member again, so `flow.c` removes the first store |
| `flip_time_measure` | `frame_time = frame = time_base() - start;` puts the `lis` of the global in front of the `mftb` |
| `float_to_exponent_text` | `value >= 10.0 && power10 <= EXPONENT_MAX` gives one `and.`, because the second operand is a local variable |
| `font_expand_4_colors` | `pixels` is a parameter that no caller sets. This keeps r9 free of other variables |
| `gamma_copy_run` | `if (item >= gamma_channel) item++;` gives a mask. `fold-const.c` makes an addition from `item < n ? item : item + 1` |
| `gamma_curve_draw_text` | an assignment stands in the condition: `if (gamma_view_left > (value = 256 - zoom * 32))`. One variable `value` holds the limit, a sum and a row |
| `gamma_spline_edit_run` | each of two arms with the same call has its own assignment of the state after it. With one assignment after the `if`, the compiler joins the calls too |
| `heap_alloc` | `rest = block->size - 8;` has its own variable. Without it, the constants of the two subtractions join |
| `image_load` | the parameter has two more names, `image` and `packed`, which are copies |
| `irq_run` | the `volatile` operand comes first in the macro `PENDING`: `BOARD->irq_pending & (mask >> (number) & 1) << (number) + 24` |
| `jtag_shift_data` | `chosen = use & 1 ? -1 : 0;` and two masks. `use & 1 ? data : bit` gives the same instructions with exchanged registers |
| `layer_set_matrix` | the index `layer_number + 1` is an argument of an inline function. A local variable exchanges r0 and r9 |
| `light_update` | `sun`, which two calls use, and `enemy_light` are variables of the function. The copy of an argument by value is free after its call |
| `mesh_hit_line` | the macro `SORT` has its own block variable `swap`. `dx`, `dy` and `dz` hold the distance from the box in `FIND_CELLS`, and the distance from the middle of a cell in `TEST_CELLS` |
| `mesh_hit_line_filtered` | the seventh argument is a structure of two words by value |
| `path_read_view` | the eight results are plain `f32` variables. A `Vec` goes to the stack |
| `plane_window_close` | width and height are unsigned, so the tests use `subfc; subfe` |
| `play_length_record`, `play_timer_stop` | the time values for the call are in a block of their own. So the second result uses the same stack place |
| `player_damage` | the constant structure is the initializer of a local variable, `Vec push = { 0.0f, 0.0f, 1.0f };` |
| `rain_init` | the coordinates for `&x`, `&y` and `&z` are three `f32`. Their places lie behind the slot for conversions |
| `rank_insert` | `s32 date = 0;` and `offset = 0` hold the zeros of the function in registers |
| `reflection_send` | the source reads the integer in the list of floats as `*(const s32 *)list`. With a union, the scheduler moves the load |
| `ride_find_height_way` | the array `side` in the loop gets its place at its first index. The product stands in one statement with the `MIN`, so the place is in front of the conversion slot |
| `ride_steer` | the test for the slow turn is a nested `if`. `&&` gives masks |
| `scenery_vehicle_setup` | returns its first argument, although no caller needs it |
| `string_copy` | `do { } while ((*to++ = *from++) && to < limit);` has an empty body. A `break` in the body turns the loop round |
| `system_buttons_read` | `buttons` holds the first read and the result. `~(first \| x)` and `~(x \| first)` give exchanged operands of `nor` |
| `text_printf` | the macros at the top of the source are those of `va-ppc.h` in GCC. They give the start of the function. `put_sign` copies the number to a second variable in front of the store of the sign, because this store makes the compiler forget the stack |
| `texture_unpack_palette` | `alpha` is a `u16`. With `s32`, `if (alpha >= 0xC000) alpha \|= 0x1000;` becomes a mask |
| `tile_page_upload` | the colors come one by one through `const u16 *from`, and the cells come two at a time through `u32 *left` and `u32 *right` |
| `trackball_read` | the parameters are `s32 *`. A store through them makes the compiler load the scalar globals again |
| `vegas_boss_carry` | the table `drop_times` is an initializer in the block of the loop. `carrier++` stands in the head of the `for` |
| `water_load_model` | the calls take the member `water->polygons`. The pointer variable gets its value after the calls |
