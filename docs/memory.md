# Memory access, addresses and the stack

## Structure copies

- A structure copy up to 32 bytes loads up to 4 registers and then stores them, and repeats this (`expand_block_move`). The last group holds the rest. The units are 4, then 2, then 1 bytes. So after a group of 3 registers, a separate `lhz; sth` is a copy of its own (`boss_walker_follower_update`).
- Copies of single members have one load and one store in turn. An assignment of a `Vec` loads all words first (`ride_drift_start`), and so does a `Vec` argument by value (`mat_rotate_vector_back`).
- A copy of more than 32 bytes calls `mem_move` (`memcpy`) with the size. The C is an assignment: `Matrix matrix = mat_identity;` copies 48 bytes (`enemy_show_ground_ring`).
- `lis; addi; lfd 0(); stfd` copies a structure of two words, for example a `Time` (`backup_load`). An `f64` has the low half of the address in the `lfd`.
- `ride_drift_look = ride_drift_place = *position;` makes the address of `ride_drift_look` first, and stores `ride_drift_place` first (`ride_drift_start`).
- `*(T *)x` as the source of a copy gives the same code as a member of this type. One base register for a member and for the target of a copy shows one structure (`stage_test_start`).
- `*normal = vec_unit(&arm);` gives the address of the target to the function in r3. `v = vec_unit(&v);` does not need a second variable.
- `target = *f(...);` makes the address of `target` in front of the call (`la_boss_battle_start`). `name_entry.rank = rank_find_place(...)` does the same, because the member is an `s16` and the function returns an `s32` (`name_entry_start`). If the types are equal, the address comes after the call.

## Stack frame

- A structure or array on the stack has a place of 16 bytes or a multiple of it, and starts at 8 + 16 * n (`boss_part_hit_line`). One of 4 or 8 bytes has a place of its own size. An address between these places is a member of the structure in front of it.
- A number gets a place of 4 bytes only if the code takes its address. Two numbers in one frame can be 4 or 8 bytes apart (`trackball_read_speed`).
- The arguments of a call that do not fit in registers are at the start of the frame, from 8. The variables come after them. A structure copy with `mem_move` counts its 3 register arguments too, so the variables then start at 24 (`shape_create_pane`).
- The arguments 9 and up are on the stack (`jtag_transfer`, `waterfall_create`), and `docs/fields.md` gives their places. The caller stores them before it loads the registers (`mars_write_mode`).
- `Vec v = { 0.0f, 0.0f, 0.0f };` calls `memset`. A `Vec` with another value copies a constant from `.rodata`. A larger table calls `memcpy` (`carrier_show_spray`).
- `s32 angles[2] = { 0xC000, 0xA000 };` stores 0 in both words first, and then the values (`los_angeles_boss_camera_run`).

If a function has free bytes in its frame, or saves registers that it does not use, the source has variables without a use:

| Free space | C |
|---|---|
| 16 bytes | `Vec unused;` (`yosemite_tower_draw`), or `s32 unused[4];` |
| 32 bytes | two `Vec`, or `Vec unused[2];` (`ray_find_target`) |
| 48 bytes | `Matrix unused;` (`enemy_draw`) |
| 4 bytes behind the other objects | `volatile s32 unused2;` (`debris_piece_run`) |
| nothing | an unused number, or an array of 8 bytes |
| registers up to r31 saved, but the last ones not used | variables of each case block, not of the function (`coin_manual_draw_value`), or a sum of two calls in two statements (`docs/functions.md`) |

An unused variable at 24 is different from the argument area of a `mem_move` call. For a variable, the compiler keeps `r1 + 24` in a register. For the argument area, it computes the address for each call.

## Stack places of block variables

- The compiler makes the place of a structure at its declaration. It makes the place of a number or of an array of 8 bytes at the first `&` or index. So `f32 time;` with `&time` can lie behind the slot for conversions, and a `Vec` lies in front of it.
- A block frees its places at its end, and the next block uses them again. Declare the structure in the block that uses it.
- `f(&v)` moves the place of `v` one block level out. In `if (a) { if (b) { Vec v; f(&v); } }`, the place is free after the outer block. In `if (a) { Vec v; f(&v); }` directly in the function body, it is never free (`way` and `normal` in `ride_move_free`).
- `({ Vec v; ...; })` frees all its places at its end, also after `&v` (`SHOOT` in `alcatraz_boss.c`).
- `{ Vec v; ...; f(&v); }` as a block of its own frees the place in front of the next statement. An assignment after `f(&v);` in the same block keeps it. So the block with `matrix` and `force` in `shot_run` ends in front of `shot->life = 0;`.
- A `static __inline__` function that gets `&direction` and `&turn` keeps both places until the end of the function (`look_along` in `boss_behavior.c`).
- The compiler takes the first free place with the exact size, then the smallest larger one. An unused structure in a block moves the next one 16 bytes up.
- A conversion in an inline function has a slot of its own in the frame of the caller (`clip` in `dct_block_gray.c`).

## Arguments by value

- A `Vec` by value makes a copy of 16 bytes in a temporary place: `lwz 0, 4, 8; stw; mr r3`. The next statement uses this place again. `mat_apply(Vec, Vec *)` has such an argument, so `mat_apply(v, &v)` needs no local copy.
- `Vec side = (Vec){ -sin_angle(...), 0.0f, cos_angle(...) };` has calls in the values. So the compiler builds the structure in a new place and then copies it, with or without the cast (`boss_aircraft_engine_update`).
- A structure of two words by value goes by address: `lfd; stfd 8(r1); addi r3,r1,8`. A plain `long long` goes in two registers. So the time values of `play_timer_stop` and `bookkeeping_values_draw` are structures.
- A call that returns a structure gets the address of the result in r3, and its first argument in r4.
- If a word comes in a register and the code stores it at 8(r1), the source takes its address: `TextureHeader *header = (TextureHeader *)&word;` (`texture_words`).

## Addresses

| Machine code | C | Example |
|---|---|---|
| address of the table, then `slwi` of the index | `ram_test_banks[id].lanes` in each statement | `ram_test_bank`, `shape_create_trail` |
| `slwi` of the index, then the address of the table | `const ModelEntry *model = &model_table[number];` | `model_draw` |
| address of the table, `slwi`, and two indexes in one row | `kinds = player_gun_kinds;`, then `kinds[kind].models[player]` | `player_shot_create` |
| `lis; addi` with the offset in the symbol | `table[i + 3]` of a global table | |
| `lwz 12(r9)` after `add` | member of a row, `motion_table[p->motion].frames`. `lwzx` with the symbol + 12 comes from a cast | `motion_blend` |
| `add r9,p,i` and `lha 752(r9)` | an array that is a member of the structure, `boss->parts[i].life` | `boss_yosemite_launcher_update` |
| `add` with the pointer first | a pointer to a structure that holds the array, `aim_set_ranges->gun[i].max_x`, or a pointer variable of the loop body | `aim_set_run` |
| `add` with the index first, the constant in the load | an array of its own, or `BLOCK_AT(block, size + 8)->size` with the sum in brackets | `heap_free` |
| `addi` of the constant, then `add` with the pointer first | `next = BLOCK_AT(block, size + 8);` without a load | `heap_free` |
| `add p,width; lbz 1()` | `(from + texture_image_width)[1]`. `from[texture_image_width + 1]` gives `add width,from` | `texture_half_gray` |
| the constant, then the scaled index | `part.polygon++; part.vertex += points;` with the union `ModelPart`. `&p->points[n]` adds the constant last | `name_letter_polygon_count` |
| index * 76 + row * 1216 | a table with two dimensions, `body_joints[body][type]`, whose rows have 16 joints of 76 bytes | `body_part_sum_forces` |
| products first, base last | a pointer argument of a `static __inline__` function | `texture_write_next_level` |

- `table[a][b]` and `table[a].start[b]` add the parts of the address in different orders.
- For a table with three dimensions, the compiler adds the last index first (`boss_walker_move`).
- `joint = &JOINT(part->owner, part); translate(&joint->place);` and `translate(&JOINT(part->owner, part).place);` give different registers for the product (`enemy_parts_place`).
- `next = i + 1; table[next]` keeps the index as a value of its own. `table[i + 1]` becomes a step of the address.

## Addresses that the code computes again

- The compiler keeps the `lis` of a symbol until the next label. A second `lis` after a branch shows a label between them. That label was the end of an `if` with its own `return`: `if (x) { f(v); return; }` (`alcatraz_boss_wait_run`). The compiler later joined this end with an equal end of the function.
- This is not true for float constants, because each use has its own `lis` (`attract_flight_init`). It is also not true for jump tables, and for addresses that the loop pass moved (`ram_test_draw`).
- Without a label between them, the end of a `do { } while (0)` macro is the cause. `docs/control.md` explains it.
- A load between the first test of a loop and the loop belongs into the loop. The loop pass moved it (`la_remove_start_place`).
- A constant or a complete address (`lis; addi`) that stays in a register behind a label is a variable: `Menu *menu = &menu_state;` (`crt_test`), or `u32 *port = EEPROM;` (`eeprom_send_command`). With `-O1`, the compiler has no other way to keep it.
- A constant that the loop pass moved in front of a loop is different. It comes after the first values of the loop variables, and only the loop uses it.
- The source can read a global again directly after it stores a value there. If no store or call is between, the compiler uses the register (`message_find`, `play_clock_run`).
- A store of a byte or through a plain pointer makes the compiler load a scalar global again. A store to a member of a structure does not.

## Steps of a variable

- An instruction with update (`lbzu`, `stwu`, `lfsu`) comes from a step of the same variable next to the access. `flow.c` joins `p = p + n` with the access. The base before and after it is one variable.
- `*target++ = pixels; *target++ = pixels;` gives `stw 0(p); stwu 4(p); addi p,p,4` (`font_expand_tall`, `clock_write`).
- `frames = *++data;` gives `lwzu 4(p)` (`motion_read_object`).
- `addi rX,rX,n` on a parameter, or on a variable with more than one definition, is `x = x + n` (`boss_gauge_draw`). The same is true for `and`, `or`, `mullw` and similar instructions.
- `debris->number = prop_debris_next_number; prop_debris_next_number++;` stores the step last (`prop_debris_create`). `debris->number = prop_debris_next_number++;` stores the step first.
- `cell = *script++; cell = *script++ << 8 | cell | color;` in two statements puts the last `addi` late (`tiles_step_list_256`).

## `volatile` and hardware registers

- A register block at a fixed address is a pointer to a structure: `lis r9,0xfe10; lwz 24(r9)` is `BOARD->irq_pending`. The macros are in `board.h` and `system.h`.
- One constant for the full address gives `lis; ori`. `lis; addi` with an offset, or `addis; addi`, comes from two additions (`network_receive`).
- `lwz` of a register without a use of the value is `BOARD->irq_mask;` with a `volatile` member (`irq_init`). Without `volatile`, the compiler removes the load.
- A `volatile u32` keeps `lwz; srwi 24`. Without `volatile`, the compiler makes `lbz` (`system_init`).
- A wait loop needs a `volatile` counter (`flip_wait`, `vblank_wait`). A local variable that goes to the stack and back is `volatile` too (`network_status_read`).

## Constants and tables

- The order in `.rodata` is the order of the functions. A `static const` table inside a function, or the initializer of a local variable, stands between the constants of this function. `docs/floats.md` gives the rules for float constants.
- A string that sets a global pointer stands at the place of its definition. Put the definition directly in front of the function whose constants follow it.
- `const char *const good = "GOOD";` stores the string first and then the pointer (`ram_test.c`). `const char *const words[] = { "OFF", "ON " };` stores the pointers first (`game_page.c`).
- The compiler stores a string or table of a `static __inline__` function at the definition of this function (`put_hex` in `text_printf.c`).
- A `u8[]` table starts at a multiple of 4. A table with two dimensions, for example `u8[][2]`, can start at each address (`coin_credit_pairs` in `coin_page.c`, `000C697F`).
- A public `const s32` that holds the number of rows is a word after the table, and code loads it from memory (`alcatraz_body_count` in `alcatraz_create_bodies`). A `static const` becomes part of the instruction.
- `{ call: ride_release }` sets a member of a union in an initializer (`waves.c`).
- `./lamach match` does not compare public tables and variables, or a static table that starts with an address. `./lamach link` compares them.

## Compiler options

- `matrix_write`, `node_write` and `render_start` match only with `-O2`. The functions before them, for example `text_transparent_set` and `chip_test_page`, match only with `-O1`.
- `crt_test`, `sound_stop` and `bookkeeping_page_run` give the same bytes with `-O1` and `-O2`. The functions next to them need `-O1`.
