# Register choice and variables

## How the compiler gives registers

- `local-alloc.c` gives registers to the values that one basic block uses. A value that lives across a call gets r29, then r28 and so on. It never gets r31 or r30.
- `global.c` gives registers to the variables that more than one basic block uses. A variable that lives across a call gets r31 first. So a value in r31 in two cases of a `switch` is one variable of the function (`yosemite_car_group_create`).
- The variable with the highest priority gets its register first. The priority is `10000 * floor_log2(uses) * uses / length`, rounded down. The length is the number of instructions in which the variable lives.
- If two priorities are equal, the variable that the source declares first gets its register first (`play_timer_start`).
- The compiler counts uses and instructions in front of the pass `combine`. So a step that `combine` removes later still changes the priority.
- A variable takes the register of a copy that it comes from or goes to, if this register is free.

To see the numbers, compile the preprocessed file with the dump option: `build/gcc-powerpc/cc1 -quiet -O1 -da file.i -o file.s`. `./lamach match` keeps the preprocessed file as `build/match/<address>.i`.

| File | Content |
|---|---|
| `file.i.lreg` | `Register 84 used 8 times across 11 insns`, for each variable |
| `file.i.greg` | `regs to allocate`, the order in which `global.c` gives registers |
| `file.i.loop` | `move-insn savings S not desirable`, a value that stays in its loop |
| `file.i.combine`, `.flow`, `.jump2` | the instructions after these passes |

## If only the registers differ

These pairs give the same instructions with different registers. Try the other form:

| Form | Other form |
|---|---|
| `if (width > 43) width = 43;` | `MIN(width, 43)` |
| `x += 6;` on a parameter | `left = x + 6;` |
| the parameter changes in a loop | a variable of its own for the loop |
| the result in a variable | the result in a parameter |
| one variable for two values, for example two squared lengths or two loops | one variable for each |
| one variable for all uses of a macro | a variable of the block for each use |
| one order of the first assignments, or of the declarations | another order |
| `a[i] = p->x;` with the member in each statement | a variable for the member |
| `index = a + b * 4 & 7;` | `index = a; index += b * 4; index &= 7;` |

More uses give a variable an earlier register. These forms add a use or an instruction, but no machine code:

| C | Example |
|---|---|
| `before = frame; before--;` in place of `before = frame - 1;` | `path_read_view` |
| `surface = quad->polygon.surface \| SURFACE_DOUBLE_SIDED; surface &= ~SURFACE_LAST;` on a `u8` | `rain_init` |
| `while ((status = network_status_read()) == NETWORK_STARTS)`, where the loop does not use `status` | `network_test` |
| `result \|= DRAW_CURVE; return result;` in place of `return result \| DRAW_CURVE;` | `gamma_command_run` |
| the `u16` variables `u` and `v` between a conversion and its store | `mesh_reflect_view` |
| `do { ... } while (0)` around the statement, as in the macros `ADD_ABOVE` and `TAKE_BEST` | `ride_choose_enemy` |

A bit field is one instruction in front of `combine`, and a shift with a mask is two. So bit fields and masks give different lengths (`mesh_test_faces`).

## Which variables the source has

- A second register for a parameter, `mr r31,r3` at the start and changes in r3 or r31, is a variable: `s32 left = x;`. The tests can use `x`, and the changes use `left` (`result_points_row_draw`).
- A copy as the last instruction of the prologue is such a variable after another assignment: `s32 drawn = 0; s32 row = y;` (`stage_text_draw`).
- If r3 has no use after the start and the code puts no other value in it, the function returns its first argument (`water_copy_words`, `scenery_vehicle_setup`).
- `mr r11,r3` after a call shows two variables for the result, one for the `return` and one for the loop (`copy` and `to` in `name_letter_model_copy`).
- If two unrelated values have the same register for the full function, they are often one variable. Examples are the sum and the root of a length, or a table value and the result of the call after it.
- `li r27,0` in front of the first test, and r27 in all stores of 0, is a variable with a start value: `s32 dy = 0;` (`auto_aim_move`).
- A variable that gets many values one after the other must be `s32`. With `u16`, the compiler makes a new register for each load (`texture_half_rgb`).
- `li r0,0` that stays in front of another assignment is a half word in a structure: `struct { s16 life; } end; end.life = 0;` (`player_shot_run`). A plain `s16` variable gets its `li` at the use.
- An `s16` or `u16` variable uses a full register. The compiler extends it with `extsh` or `clrlwi` after each change, and joins the extension with a load.
- `n = value / 10000; digits.a = n;` with one `n` for all digits keeps one register. Expressions with the member take r0.
- `limit = r * 2; if (c) limit = ...` and a conditional expression have different numbers of assignments. If one pair of registers changes places, try the statements.

## The number of source lines

With `-O1`, `preserve_subexpressions_p` in `expr.c` gives each part of an expression a new register near the start of a loop. After a limit, the parts use the variable of the assignment. The limit depends on the numbers of the instructions, and each statement on a new line uses one more number. A macro with many statements is one line.

So the lines in front of a place in a loop can change the registers there (`mesh_test_face_list_filtered`). If only one arm early in a loop is different, join or split lines in front of it. `cc1 -dr` writes the numbers to `file.i.rtl`.

## Arguments

- A prototype can have narrow parameters (`u16`, `u8`, `s16`, `s8`). Then the caller keeps `mr r3,r27` in front of the first call, although r3 holds the value. The jump pass deletes a copy only if both sides have the same size.
- `clrlwi rX,rX,16` for each parameter at the start of a function shows narrow parameters (`image_draw_part`). But a function can also mask a full word itself: `sound_command` gets constants that do not fit in 16 bits.
- The compiler converts the operands of a narrow argument. `x + (-2)` for a `u16` parameter becomes an addition of 0xFFFE, and `x - 2` becomes `addi rD,rA,-2` (`ranking_draw_team`).
- `x * 2` and `x << 1` give a narrow argument different priorities (`number_digits[i] * 2` in `number_large_draw`).
- An `s32` global or member for a `u16` parameter gives `lhz` at the address + 2. It is not a symbol of its own.
- The compiler does the last step of each argument together with the move to its register. So the first steps of all arguments come first, then the last steps in the order of the arguments. `x * 3` as the third argument gives `slwi r5,r0,1` early and `add r5,r5,r0` late (`extra_count_draw`).
- `f(x++, y)` gives `mr r3,x; addi x,x,1`. `x++; f(x, y);` gives the `addi` first (`bonus_popup_draw`).
- `f(++bank)` and `f((u8)(bank + 1))` give the same instructions, but `bank` has more uses in the first form (`chip_test_run_rom`).
- If a global or a 16-bit member is in front of the call, `extsh` directly after the call shows that the source stores the result in a variable first: `s32 angle = atan2_angle(x, z);` with an `s16` function. In the expression, the load of the other operand comes first. If the call is the first operand, both forms give the same code.

## Small numbers in memory

- `sth r0,256(r29); clrlwi r0,r0,16` is a second read of the field: `enemy->combo = enemy->combo + enemy->combo_step;`, and then `enemy->combo * enemy->part_score` (`score_enemy_combo_hit`). The compiler still has the value in the register and only extends it. A variable for the sum gives a sum of full words, and the operands of `add` change places.
- `lhz r11; extsh r0,r11` with more uses of r11 is a signed field that the source reads more than once (`turret->rotation.y` in `tank_turret_update`).
- In the sum of two half words in memory, the first operand of `add` is the operand that the code reads last. `p->h = p->h + p->k` gives `lhz r9,h; lhz r0,k; add r0,r0,r9`.
- One read that extends the sign proves a signed field. A store, and a read that goes to a small place again, fit both signs (`prop_create`). `*(s16 *)&p->h` gives another form of the address.
- `if (++p->time > 39)` on an `s16` field gives `lhz; addic; sth; extsh`. `p->ai_count++ < p->ai_count2` in a test gives the extension of the old value (`ai_jump_down`). A variable, `v = p->count; p->count = v + 1;`, gives `lha; addi`.
- `p->motion = motion; f(p, motion);` has no `extsh`. `f(p, p->motion)` after the store has one.
- `lbz r0,3(r9)` for an `s32` global is an assignment to a `u8` member, `menu->current = test_menu_count - 1;` (`test_mode_run`). The compiler makes the load as narrow as the store.
- `((s16)atan2_angle(x, z) - boss->rotation.y) & 0xFFFF` loads the full word of `boss->rotation.y`. `(u16)(boss->rotation.y - boss->jump_speed)` loads the half word (`alcatraz_boss_choose_motion`).
- `angle = atan2_angle(x, z) - boss_part->owner->rotation.y; angle &= 0xFFFF;` keeps the mask as an instruction. The cast `(u16)(...)` of the same difference gives other code (`player_bullet_hit`).
