# Control flow

An arm is one side of an `if` or one case of a `switch`. The join is the first code after all arms. `jump.c`, `loop.c` and the other names with `.c` are files of the compiler in `build/gcc-powerpc/gcc/`.

## Equal ends of two arms

- `find_cross_jump` in `jump.c` runs after register allocation. It joins equal instructions at the end of two arms, and one equal instruction is sufficient. So write the full statement in each arm, also a call, a `return` or a store.
- `if (x == 1) f(144); else f(143);` gives `cmpwi; li r3,143; bne; li r3,144; bl` (`coin_sound_play`). The test names the constant that comes second in the ROM. A variable or `?:` for the argument gives a mask.
- With two strings, a call in each arm gives `lis r3; addi r3,r3; b` two times and one `bl` (`gamma_bank_menu_run`). A variable for the string gives `lis r9; addi r3,r9`.
- `if (c) g = 1; else g = 0;` gives `lis r9; li r0,1; b`, `lis r9; li r0,0` and one `stw` (`game_run`). A variable gets one `lis` after the join.
- When two arms go to one short test or call, the source has this test or call in each arm (`mesh_test_face_list`). One `goto` or one statement after the `if` joins too much.
- `cmpwi; bne; li r3,-1; b` with a second branch back to the `li` is a `goto` into the first `if` (`coin_use_credits`). Two `return -1;` put the block after the second test.
- The loop pass counts the statements of each arm before the compiler joins them. If the ROM loads a constant in front of the loop, use this constant in each arm (`mesh_test_faces_filtered`).

## Order of two parts

- `if (!c) { A; return a; } B; return b;`: both parts end in a jump. If no part has a label inside, `jump.c` exchanges them. So the part that comes first in the ROM is the second part in the source (`vegas_has_boss_started`).
- A part with an inner `if` or a loop has a label inside. The order in the ROM is then the order in the source.
- A `void` function has no jump at the end of the last part, so there is no exchange.

| Machine code | C | Example |
|---|---|---|
| `mr. r3,r3; bne; li r3,0; b; lwz` | `if (p) return p->id; return 0;` | `enemy_create_id` |
| `mr. r9,r3; li r3,0; beq; lwz` | `if (p == 0) return 0; return p->id;` | |
| `blt L; lfs f1 (-1.0); b; L: fmr` | `if (best < limit) return best; return -1.0f;` | `ray_find_target` |
| `li r3,1; cror; bns` behind the first compare, and `cror; bns; li r3,0` behind the second | `if (t >= 0 && t <= 1.0) return 0; return 1;` | `camera_line_clear` |
| a copy of the parameter in r31, one `mr r3,r31` at the end | one result variable and one `return` | |
| `bne; li r3,0; b END`, then the main part | `if (f() == 0) result = 0; else { ...; result = 1; } return result;` | `place_editor_set` |

## Tests

- `a && b` with two simple operands gives one `and.` of two masks. Two branches come from nested `if` (`vegas_ground_draw`), or from operands in memory that a branch protects.
- `if (a) { if (b) { ...; return; } } rest` gives two branches. The second branch goes to the code of `rest`.
- `if (a > 1 && b > 2) A; else B;` keeps the value of `a` in a register for `B`. `if (a < 2 || b < 3) B; else A;` puts a label in front of `A`, so the ROM loads `a` again there (`gamma_spline_edit_run`).
- If the code loads a global again directly after its test, there are two possible causes. The first is a label between the two loads: an `else if`, or an earlier arm with its own `return` (`rank_lists_load`, `enemy_status`). The second is `volatile` (`irq3_time_measure`).
- `lhz; andi. 1; bne; andi. 4` with one load is `if (!(v & 1)) { if (v & 4) ... }`. Two loads are `if (v & 1) ...; else if (v & 4) ...`.
- `a (op) b` and `b (op) a` give exchanged operands of `cmpw`.

| C | Machine code |
|---|---|
| `(x & 1) && !(x & 8)` | `andi. 9; cmpwi 1` |
| `x == 0 \|\| x == 1`, `x >= 0 && x <= 7` | one `cmplwi` |
| `x > 0x2000 && x < 0x6000` | `addi -8193; cmplwi 16382` |
| the same test of a pointer | two compares, no subtraction (`transfer_add`) |
| `x == 11 \|\| x == 9` | `xori; subfic; adde` two times, then `or.` |
| `x == 0 \|\| x > 14` with an unsigned `x` | `or.` of two masks |
| `++x == 120 \|\| x == 150 \|\| x == 180` | joins the last two tests. With `x++;` as a statement, it joins the first two |
| `(a \|\| b) \|\| (c \|\| d)` | two range tests with a branch each. Without the brackets, one `or.` of parts (`water_far_run`) |
| `if (a != 1 \|\| b) { work }` | `or.`. The form `if (a == 1 && !b) return; work` gives `and.` |
| `(x & 7) < 6` | `cmplwi` for `u32`, `cmpwi` for `s32` |
| `x - step > 0` with unsigned operands | `cmpw; beq` (`palette_edit`) |
| `x < size` with `sizeof` in `size` | `clrlwi 16; cmplwi` for an `s16`, because the compare is unsigned |
| `cosine < 0.0f ? forward_squared <= -limit : forward_squared <= limit` | two float compares that join at one `cror` (`view_has_point_or_near`) |

## Values without a branch

If an arm only sets a variable, `jump.c` replaces the branch with a mask. The mask comes from the carry (`subfe`), from the sign (`srawi`) or from the condition register (`mfcr`). The masks are the same for an `if` statement and for `?:`, but the registers can differ.

| Machine code of the mask | C | Example |
|---|---|---|
| `xor; addic -1; subfe; addi -1; and; andc; or` | `if (a != b) key--;` | `palette_animation_run` |
| `addic -1; subfe; addi 1; and; andc; or` | `if (t) i++;` | `la_hide_half_traffic` |
| `addi -1; or; srawi 31; addi 1; and; andc; or` | `if (life > 0) count++;` | `boss_yosemite_launcher_update` |
| `cmpwi 2; mfcr; rlwinm 5; neg; addi -1; and; andc; or` | `if (active_player_count > 1) damage--;` | `player_bullet_hit` |
| `srawi 31; xor; subf; srawi 31; and`, then `andc` or `nor`, then `or` | `if (place == 0) place++;`, `if (value == 0) first = 6;` | `name_place_digit_draw`, `number_split` |
| `nor; srawi 31; and` | `if (x < 0) x = 0;` | `ai_level_set` |
| `srawi 31; subf; srawi 31; and` | `if (x <= 0) x = 0;` | `loading_bar_draw` |
| `cmpwi 16; mfcr; rlwinm 5; neg; and; nor; clrlwi; or` | `if (x > 15) x = 15;` | `ai_level_set` |
| `subfic; subfe; nand; and; nor; rlwinm; or` | `if (kind > 2) kind = 2;` with an unsigned `kind` | `car_setup` |
| the same without `nand` | `if (x < 3) x = 2;` with an unsigned `x` | |
| `subfic; subfe; nand; and` | `if (player >= COUNT(coin_state.slot)) player = 0;` with an unsigned `player` | `coin_count_needed` |
| `cmpw; cror; mfcr; rlwinm 8; neg; and; andc; or` | `MIN(a, b)`, which is `a < b ? a : b`. `a <= b ? a : b` and `if (a > b) a = b;` give the same | `stage_result_job_update` |
| the same without `cror`, `rlwinm 5` | `if (a >= b) a = b;` | |
| `xori; srawi; xor; subf; srawi; and; andc; or` | `gunners == GUNNER_1 ? first : second` | `stage_result_draw` |
| `clrlwi; neg; srawi 31; and; andc; or` | `chosen = use & 1 ? -1 : 0; (data & chosen) \| (bit & ~chosen)` | `jtag_shift_data` |
| `srawi; xor; subf; srawi; rlwinm` | `both ? 48 : 0` | `final_result_page_draw` |
| `cmpwi 12289; mfcr; rlwinm 5; neg` and two `rlwinm` | `__builtin_abs(x) > 12288 ? 4 : 2`. Without `__builtin_abs`: `cmpwi 12288; cror; mfcr; neg` | `ride_find_side_way` |
| `rlwinm; neg; srawi 31` | `!(planes & SECOND_PAIR) ? 0xFFFF : 0xFFFF0000` | `plane_window_open` |
| `cmpwi 103; mfcr; neg; and; nor; andi. 102; or; subfic 102` | `102 - MIN(x, 102)` with `(a) < (b) ? (a) : (b)` | `stage_result_draw` |
| `cmpwi 3; bgt; cmpwi 0; blt; ...; b; li 0` | `MAX(MIN(3, number), 0)` | `vegas_create_tank` |

- `x < 440 ? x : 440` compares with 441, and `x > 440 ? 440 : x` compares with 440. The direction of the test and the place of the constant in a macro change the machine code.
- `x < 59 ? 4 : SCREEN_COLUMNS - x` as its own variable gives a mask (`rank_tab_draw`). In some argument lists, the same expression gives branches.
- `if (x == 0) x = 0; else x--;` gives a branch. `if (x) x--;` gives a mask.
- `c ? 5 : x >> n` gives a mask. `if` and `else` with the same values give a branch.
- `if (c) hit = 1; else hit = 0;` and `hit = c;` give different registers. For a store to a global, the `if` gives branches and `g = c;` gives `mfcr`.
- In `if (player == 0) { x = 3; y = 45; } else { x = 35; y = 45; }`, the second statement of the arms stops the mask form (`start_prompt_draw`).
- `result = 0; if (a) result |= 1;` gives `and` and `andc` forms. `result &= mask` in the machine code is `if (...) result = 0;`.

## `switch`

- The compiler chooses the order of the compares. The order of the case blocks is the order in the source.
- From five case labels on, the compiler writes a jump table. `case SPARK_COLOR_NONE: default:` counts as one label (`spark_shower_run`).
- The table goes from the smallest to the largest label. If its first or last rows go to the default, the source has labels for them (`ai_attack`).
- `cmpwi 1; beq; bgt; cmpwi 0; bne` is `case LINK_MASTER:` (0), `case LINK_SLAVE:` (1) and `case LINK_SATELLITE: default:` (2) (`network_init`).
- `cmplwi` between the compares shows an unsigned value (`assign_list_show`).
- Cases with equal ends stay separate in the source, each with its own `break`. With fall through, a constant stays in its register for the next case.
- `s32 phase = time & 7; if (phase == 0) ... else if (phase == 5) ...` does each test in front of its arm (`shard_update`). A `switch` does all tests first.

## Loops

- `duplicate_loop_exit_test` in `jump.c` copies the test of a `while` or `for` loop to the top, if it has at most 20 instructions and no call. The ROM then has a copied test, or `b` to the test at the end. Both forms come from `while` or `for`.
- A loop without a test in front of the first pass is `do { } while (...)`.
- `while (*from) *to++ = *from++;` reads the memory two times: `lbz r0; mr r9,r0; cmpwi r0,0` (`text_append`). A variable for the value gives one `lbz` without `mr`.
- `while (n-- > 0)` gives `mr r0,n; addi n,n,-1; cmpwi r0,0` (`backup_read`). `while (n--)` with an unsigned `n` gives `cmpwi n,0; addi`. With a signed `n`, it gives the first form (`crc16_bank`).
- `for (i = 0; i < a - b; i++)` tests with `cmpw a,b; beq` in front of the loop (`jtag_shift_data`).
- All steps in the head, `i++, to++, from++`, put the counter first. `piece++;` in the body puts the counter last (`glass_window_update`).
- `for (i = 0, count = 0; ...)` and `count = 0;` in front of the loop give different registers.
- If the limit is a public `const` global, the ROM loads it two times, the second time directly in front of the loop (`yosemite_create_valley_drums`). If the loop has a call, the code loads a plain global in each pass.
- An arm that ends with `break` or `return` moves to the place behind the last unconditional jump in front of the loop (`mem_find`). Write a `for` or `while` with `break`, without `goto`.
- `do { ...; if (x) break; ... } while (0);` moves its arms in the same way (`shot_run`).
- A test that does not change in the loop moves in front of it: `andi.; mfcr` before the loop and `mtcrf; beq` in it. The source has the plain test (`gamma_curve_draw_lines`).
- The loop pass moves a load only if no store in the loop can change the value. A store through a pointer to the same type stops it. The addresses still move.
- `threshold * savings * life >= insn count` in `loop.c` decides if a constant moves out of a loop. So a loop with more instructions before `combine` keeps the constant inside. Each assignment to a bit field adds three instructions.
- Braces around the one statement of an inner loop can add block notes, which the loop pass counts. `for (...) rank_stage_team[j][i] = rank_default_stage_team[i];` without braces keeps the address of `rank_stage_team` in the outer loop (`rank_lists_reset`).
- `goto` into a loop stops the loop pass. No value then moves out of the loop.
- A dead store at the start of a loop, `game_loop_step = 0; game_loop_step = 1;`, leaves its `li` in front of the loop. All other zeros of the function use this register (`game_loop`).

## End of a macro

`do { } while (0)` makes no instruction, but its end stops the common subexpression pass. After it, the compiler makes each address and constant again. `loop.c` and `flow.c` count the variables in the body one more time, so they get their registers earlier.

If the ROM makes an address again without a label between the two places, put the macro there. `TRACE` in `prop.c` and `DEBUG_POINT` in `player_status.c` are such macros. `ADD_ABOVE` and `TAKE_BEST` in `ride.c` change the order of the registers.
